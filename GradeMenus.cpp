#include "GradeMenus.h"

#include "ClassStats.h"
#include "Common.h"
#include "Distribution.h"
#include "InputValidation.h"
#include "PersonalGradeExport.h"
#include "Ranking.h"
#include "ReportExporter.h"

#include <algorithm>
#include <iomanip>
#include <utility>

using namespace std;

namespace sms {
namespace {

namespace fs = filesystem;

double scoreToGpa(int score) {
    if (score < 60) return 0.0;
    return (score - 60) / 10.0;
}

// 账号可含中文或标点，转成固定安全字符后再用作目录名。
string accountFolder(const string& id) {
    const string digits = "0123456789abcdef";
    string result;
    for (unsigned char ch : id) {
        result += digits[ch / 16];
        result += digits[ch % 16];
    }
    return result;
}

}  // namespace

GradeMenus::GradeMenus(const StudentRepository& students, GradeRepository& grades,
                       const SubjectRepository& courses, const OperationLog& log,
                       fs::path exportRoot, fs::path chartTemplate)
    : students_(students), grades_(grades), courses_(courses), log_(log),
      exportRoot_(std::move(exportRoot)), chartTemplate_(std::move(chartTemplate)) {}

const CourseDetails* GradeMenus::selectCourse(const string& prompt) const {
    for (const auto& id : courses_.all()) cout << "  " << courses_.label(id) << '\n';
    if (courses_.all().empty()) {
        cout << "暂无课程，请联系管理员添加。\n";
        return nullptr;
    }
    const string choice = readLine(prompt);
    if (choice.empty()) return nullptr;
    const auto* course = courses_.find(choice);
    if (!course) cout << "找不到课程，或课程名称重复，请输入课程编号。\n";
    return course;
}

void GradeMenus::showStudentGrades(const Student& student) const {
    int total = 0, count = 0;
    double credits = 0, points = 0;
    cout << "学号 " << student.id << "  姓名 " << student.name << '\n';
    cout << fixed << setprecision(2);
    for (const auto& id : courses_.all()) {
        cout << courses_.label(id) << "：";
        const auto* grade = grades_.find(student.id, id);
        if (!grade) {
            cout << "未录入\n";
            continue;
        }
        const double credit = courses_.find(id)->credit;
        const double gpa = scoreToGpa(grade->score);
        cout << grade->score << "（绩点 " << gpa << "）\n";
        total += grade->score;
        ++count;
        credits += credit;
        points += gpa * credit;
    }
    if (!count) cout << "暂无已录入成绩。\n";
    else {
        cout << "总分：" << total << "  平均分：" << (double)total / count
             << "  加权绩点：" << (credits > 0 ? points / credits : 0) << '\n';
    }
}

void GradeMenus::showStudentRank(const Student& student) const {
    const auto classmates = students_.inClasses({student.classId});
    const string choice = readLine("1 总分  2 平均分  3 单科  其他返回：");
    string courseId;
    if (choice == "3") {
        const auto* course = selectCourse("课程编号（回车取消）：");
        if (!course) return;
        courseId = course->id;
    } else if (choice != "1" && choice != "2") {
        return;
    }
    const auto metric = choice == "1" ? RankMetric::Total : RankMetric::Average;
    const auto ranked = buildClassRank(classmates, grades_, courseId, RankOrder::Desc, metric);
    for (const auto& entry : ranked) {
        if (entry.student->id == student.id) {
            cout << "我的班级排名：第 " << entry.rank << " 名（共 " << ranked.size()
                 << " 人有成绩）\n";
            return;
        }
    }
    cout << "暂无个人排名。\n";
}

void GradeMenus::exportStudentGrades(const Student& student) const {
    const string choice = readLine("1 导出全部  2 导出单科  其他返回：");
    string courseId;
    if (choice == "2") {
        const auto* course = selectCourse("课程编号（回车取消）：");
        if (!course) return;
        courseId = course->id;
    } else if (choice != "1") {
        return;
    }

    vector<PersonalGradeRow> rows;
    for (const auto* grade : grades_.byStudent(student.id)) {
        const auto* course = courses_.find(grade->subject);
        rows.push_back({student.id, grade->subject, course ? course->name : grade->subject, grade->score});
    }
    const auto folder = exportRoot_ / "students" / accountFolder(student.id);
    const auto file = folder / (courseId.empty() ? "all.txt" : "course-" + accountFolder(courseId) + ".txt");
    error_code error;
    fs::create_directories(folder, error);
    string message;
    if (error || !exportPersonalGrades(rows, student.id, courseId, file.string(), message)) {
        cout << (error ? "无法创建导出目录。" : message) << '\n';
        return;
    }
    cout << "已导出：" << file.string() << '\n';
    log_.append(student.id, "学生", "导出个人成绩", courseId.empty() ? "全部科目" : courseId);
}

void GradeMenus::recordGrade(const User& teacher, const vector<string>& classIds) {
    const string studentId = readLine("学号（回车取消）：");
    if (studentId.empty()) return;
    const auto* student = students_.find(studentId);
    if (!student || find(classIds.begin(), classIds.end(), student->classId) == classIds.end()) {
        cout << "学号不存在或该学生不在所辖班级内。\n";
        log_.append(teacher.id, "教师", "录分拒绝", "学号 " + studentId);
        return;
    }
    const auto* course = selectCourse("课程编号（回车取消）：");
    if (!course) return;
    const auto* original = grades_.find(studentId, course->id);
    const string oldValue = original ? to_string(original->score) : "未录入";
    cout << "当前成绩：" << oldValue << '\n';
    const string text = readLine("新成绩（0～100 整数，回车取消）：");
    if (text.empty()) return;
    int score;
    if (!parseIntInRange(text, 0, 100, score)) {
        cout << "请输入 0 到 100 的整数。\n";
        return;
    }
    auto pending = grades_;
    if (!pending.upsert({studentId, course->id, score}) || !pending.save()) {
        cout << "保存成绩失败，请检查 scores.txt。\n";
        return;
    }
    const string action = original ? "改分" : "录分";
    grades_ = std::move(pending);
    cout << "成绩已保存：" << score << '\n';
    log_.append(teacher.id, "教师", action, studentId + " " + course->id + " " + oldValue + " -> " + text);
}

void GradeMenus::showClassRank(const string& classId) const {
    const string choice = readLine("1 总分  2 平均分  3 单科  其他返回：");
    string courseId;
    if (choice == "3") {
        const auto* course = selectCourse("课程编号（回车取消）：");
        if (!course) return;
        courseId = course->id;
    } else if (choice != "1" && choice != "2") {
        return;
    }
    const string direction = readLine("1 降序  2 升序：");
    if (direction != "1" && direction != "2") return;
    const auto order = direction == "2" ? RankOrder::Asc : RankOrder::Desc;
    const auto metric = choice == "1" ? RankMetric::Total : RankMetric::Average;
    const auto ranked = buildClassRank(students_.inClasses({classId}), grades_, courseId, order, metric);

    if (ranked.empty()) cout << "暂无排名数据。\n";
    else {
        cout << fixed << setprecision(2);
        cout << "排名\t学号\t姓名\t总分\t平均分";
        if (!courseId.empty()) cout << "\t单科";
        cout << '\n';
        for (const auto& entry : ranked) {
            cout << entry.rank << '\t' << entry.student->id << '\t' << entry.student->name
                 << '\t' << entry.total << '\t' << entry.average;
            if (!courseId.empty()) cout << '\t' << entry.courseScore;
            cout << '\n';
        }
    }
}

void GradeMenus::showClassStats(const string& classId) const {
    const auto* course = selectCourse("课程编号（回车取消）：");
    if (!course) return;
    vector<int> scores;
    for (const auto* student : students_.inClasses({classId})) {
        const auto* grade = grades_.find(student->id, course->id);
        if (grade) scores.push_back(grade->score);
    }
    ClassStats stats;
    if (!calculateClassStats(scores, stats)) {
        cout << "该班该科暂无成绩。\n";
        return;
    }
    cout << classId << " " << courses_.label(course->id) << '\n'
         << "已录人数：" << stats.count << "  最高分：" << stats.highest << "  最低分：" << stats.lowest
         << fixed << setprecision(2) << "  平均分：" << stats.average << '\n'
         << "及格人数：" << stats.passCount << "  不及格人数：" << stats.failCount
         << "  及格率：" << stats.passRatePercent << "%\n";
}

void GradeMenus::showClassDistribution(const User& teacher, const string& classId) const {
    const string choice = readLine("1 全部科目  2 单科  其他返回：");
    const auto students = students_.inClasses({classId});
    ScoreDistribution distribution;
    if (choice == "1") {
        distribution = buildAllDistribution(students, grades_);
    } else if (choice == "2") {
        const auto* course = selectCourse("课程编号（回车取消）：");
        if (!course) return;
        distribution = buildCourseDistribution(students, grades_, course->id);
    } else {
        return;
    }
    printDistribution(distribution);
    if (distribution.total == 0) return;

    const auto folder = exportRoot_ / "teachers" / accountFolder(teacher.id) / "charts";
    error_code error;
    fs::create_directories(folder, error);
    const auto output = folder / "score_distribution.html";
    if (!error) fs::copy_file(chartTemplate_, output, fs::copy_options::overwrite_existing, error);
    if (error || !exportDistributionJs(distribution, (folder / "distribution.js").string())) {
        cout << "图表文件导出失败，请检查模板和导出目录。\n";
        return;
    }
    cout << "用浏览器打开：" << output.string() << '\n';
    log_.append(teacher.id, "教师", "导出成绩分布", classId);
}

void GradeMenus::exportTeacherReports(const User& teacher, const vector<string>& classIds) const {
    if (classIds.empty()) return;
    const auto folder = exportRoot_ / "teachers" / accountFolder(teacher.id);
    ReportExporter exporter(students_, grades_, courses_, folder.string(), nullptr, classIds);
    const auto files = exporter.exportAll(nowStamp());
    for (const auto& file : files) cout << "已生成：" << file << '\n';
    if (files.size() != 4) cout << "部分或全部报表生成失败，请检查导出目录。\n";
    log_.append(teacher.id, "教师", "导出所辖班级报表", "生成 " + to_string(files.size()) + " 份");
}

}  // namespace sms
