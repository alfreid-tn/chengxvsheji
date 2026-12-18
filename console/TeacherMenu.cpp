#include "TeacherMenu.h"

#include "ClassStats.h"
#include "Common.h"
#include "Distribution.h"
#include "Ranking.h"
#include "ReportExporter.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <utility>

using namespace std;
namespace fs = filesystem;

namespace sms {
namespace {

string joinClasses(const vector<string>& classes) {
    if (classes.empty()) return "未分配";
    string out;
    for (size_t i = 0; i < classes.size(); ++i) {
        if (i) out += "、";
        out += classes[i];
    }
    return out;
}

void printStudents(const vector<const Student*>& list) {
    cout << "共 " << list.size() << " 条\n";
    if (list.empty()) return;
    cout << "学号\t姓名\t性别\t年级\t班级\t联系方式\n";
    for (const auto* s : list) {
        cout << s->id << '\t' << s->name << '\t' << s->gender << '\t'
                  << s->grade << '\t' << s->classId << '\t' << s->phone << '\n';
    }
}

string readField(const string& label, const string& current) {
    const string v = readLine(label + " [" + current + "]: ");
    return v.empty() ? current : v;  // 直接回车 = 保持原值
}

}  // namespace

TeacherMenu::TeacherMenu(SchoolData& data, const User& teacher, const fs::path& chartTemplate)
    : Menu(data, teacher), classes_(data.classes.classesOfTeacher(teacher.id)),
      chartTemplate_(chartTemplate) {}

bool TeacherMenu::handleChoice(int choice) {
    switch (choice) {
        case 1: listStudents(); break;
        case 2: searchStudents(); break;
        case 3: editStudent(); break;
        case 4: recordGrade(); break;
        case 5: importClassGrades(); break;
        case 6: searchGrades(); break;
        case 7: openGradeReview(); break;
        case 8: showClassRank(); break;
        case 9: showClassStats(); break;
        case 10: showClassDistribution(); break;
        case 11: exportReports(); break;
        case 12: changePassword(); break;
        case 13: showLoginHistory(); break;
        default: cout << "无效选项。\n"; break;
    }
    return true;
}

void TeacherMenu::showMenu() const {
    cout << "\n╔═══════════════════════════════════════════════╗\n"
         << "║                   教师界面                    ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                 【学生信息】                  ║\n"
         << "║                  1. 学生列表                  ║\n"
         << "║            2. 按学号/姓名检索学生             ║\n"
         << "║                3. 编辑学生信息                ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                 【成绩管理】                  ║\n"
         << "║             4. 录入或修改学生成绩             ║\n"
         << "║            5. 批量导入所辖班级成绩            ║\n"
         << "║          6. 查询所辖班级成绩和总绩点          ║\n"
         << "║                7. 成绩复核处理                ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                【统计与报表】                 ║\n"
         << "║                  8. 班级排名                  ║\n"
         << "║                9. 班级单科统计                ║\n"
         << "║         10. 成绩分布（柱状图和饼图）          ║\n"
         << "║             11. 导出所辖班级报表              ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                 【个人账号】                  ║\n"
         << "║               12. 修改登录密码                ║\n"
         << "║             13. 查看我的登录记录              ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                  0. 返回上级                  ║\n"
         << "╚═══════════════════════════════════════════════╝\n\n";
}

bool TeacherMenu::hasClasses(const string& action) const {
    if (!classes_.empty()) return true;
    cout << "你尚未分配所辖班级，无法访问班级成绩。\n";
    data_.log.addlog(user_.id, "教师", action, "失败：未分配班级");
    return false;
}

bool TeacherMenu::teachesClass(const string& classId) const {
    return find(classes_.begin(), classes_.end(), classId) != classes_.end();
}

string TeacherMenu::selectClass(const string& action) const {
    if (!hasClasses(action)) return "";
    cout << "所辖班级：" << joinClasses(classes_) << '\n';
    const string classId = classes_.size() == 1 ? classes_.front()
        : readLine("请输入班级编号（回车取消）：");
    if (classId.empty() || teachesClass(classId)) return classId;

    cout << "该班级不在所辖范围内。\n";
    data_.log.addlog(user_.id, "教师", action, "失败：班级 " + classId + " 不在所辖范围");
    return "";
}

void TeacherMenu::listStudents() const {
    if (classes_.empty()) {
        cout << "你尚未在所辖班级表中被分配班级，无法查看学生。\n";
        data_.log.addlog(user_.id, "教师", "查看学生列表", "失败：未分配班级");
        return;
    }
    cout << "\n---- 学生列表（所辖班级：" << joinClasses(classes_) << "）----\n";
    printStudents(data_.students.inClasses(classes_));
    data_.log.addlog(user_.id, "教师", "查看学生列表", "所辖班级");
}

void TeacherMenu::searchStudents() const {
    if (classes_.empty()) {
        cout << "你尚未被分配所辖班级，无法检索学生。\n";
        data_.log.addlog(user_.id, "教师", "检索学生资料", "失败：未分配班级");
        return;
    }
    const string key = readLine("关键字（学号或姓名的一部分，直接回车显示全部）: ");
    if (!cin) return;
    cout << "\n---- 检索结果（所辖班级：" << joinClasses(classes_) << "）----\n";
    printStudents(data_.students.search(key, classes_));
    data_.log.addlog(user_.id, "教师", "检索学生资料", "所辖班级");
}

void TeacherMenu::editStudent() {
    if (classes_.empty()) {
        cout << "你尚未被分配所辖班级，无法编辑学生。\n";
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：未分配班级");
        return;
    }
    const string id = readLine("要编辑的学生学号（直接回车取消）: ");
    if (id.empty()) return;

    const Student* s = data_.students.find(id);
    if (!s) {
        cout << "未找到学号 " << id << " 的学生档案。\n";
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：学号 " + id + " 不存在");
        return;
    }
    if (!teachesClass(s->classId)) {
        cout << "该学生（" << s->classId << "）不在你所辖班级内，无权编辑。\n";
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：学号 " + id + " 不在所辖班级");
        return;
    }

    cout << "\n当前信息：\n";
    cout << "学号  : " << s->id << "（不可改）\n"
              << "姓名  : " << s->name << "\n"
              << "性别  : " << s->gender << "\n"
              << "年级  : " << s->grade << "\n"
              << "班级  : " << s->classId << "\n"
              << "联系方式: " << s->phone << "\n";
    cout << "逐项输入新值，直接回车表示保持原值。\n";

    Student updated = *s;
    updated.name = readField("姓名", s->name);
    updated.gender = readField("性别(男/女)", s->gender);
    updated.grade = readField("年级", s->grade);
    updated.classId = readField("班级", s->classId);
    updated.phone = readField("联系方式", s->phone);

    if (!cin) return;
    if (!teachesClass(updated.classId)) {
        cout << "目标班级不在你所辖班级内，请由管理员调整。\n";
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：学号 " + id + " 的目标班级越权");
        return;
    }
    string error;
    if (!validateStudent(updated, error)) {
        cout << "保存失败：" << error << '\n';
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：学号 " + id + "，" + error);
        return;
    }
    auto pending = data_.students;
    if (!pending.update(updated) || !pending.save()) {
        cout << "保存失败，请检查 data/students.txt 是否可写。\n";
        data_.log.addlog(user_.id, "教师", "编辑学生信息", "失败：无法保存学号 " + id);
        return;
    }
    data_.students = std::move(pending);
    cout << "已保存。\n";
    data_.log.addlog(user_.id, "教师", "编辑学生信息", "学号 " + id);
}

void TeacherMenu::recordGrade() {
    if (!hasClasses("录入或修改成绩")) return;
    const string studentId = readLine("学号（回车取消）：");
    if (studentId.empty()) return;
    const auto* student = data_.students.find(studentId);
    if (!student || !teachesClass(student->classId)) {
        cout << "学号不存在或该学生不在所辖班级内。\n";
        data_.log.addlog(user_.id, "教师", "录分拒绝", "失败：学号 " + studentId + " 不存在或不在所辖班级");
        return;
    }
    const CourseDetails* course = selectCourse("录入或修改成绩");
    if (!course) return;
    const string target = studentId + " " + course->id;
    const auto* original = data_.grades.find(studentId, course->id);
    const string action = original ? "改分" : "录分";
    const string oldValue = original ? to_string(original->score) : "未录入";
    cout << "当前成绩：" << oldValue << '\n';
    const string text = readLine("新成绩（0～100 整数，回车取消）：");
    if (text.empty()) return;
    int score;
    if (!parseIntInRange(text, 0, 100, score)) {
        cout << "请输入 0 到 100 的整数。\n";
        data_.log.addlog(user_.id, "教师", action, "失败：" + target + "，成绩须为 0 到 100 的整数");
        return;
    }
    auto pending = data_.grades;
    if (!pending.upsert({studentId, course->id, score}) || !pending.save()) {
        cout << "保存成绩失败，请检查 scores.txt。\n";
        data_.log.addlog(user_.id, "教师", action, "失败：" + target + "，无法保存成绩");
        return;
    }
    data_.grades = std::move(pending);
    cout << "成绩已保存：" << score << '\n';
    data_.log.addlog(user_.id, "教师", action, target + " " + oldValue + " -> " + text);
}

void TeacherMenu::showClassRank() const {
    const string classId = selectClass("查询班级排名");
    if (classId.empty()) return;

    const string choice = readLine("1 总分  2 平均分  3 单科  其他返回：");
    string courseId;
    if (choice == "3") {
        const CourseDetails* course = selectCourse("查询班级排名");
        if (!course) return;
        courseId = course->id;
    } else if (choice != "1" && choice != "2") {
        return;
    }
    const string direction = readLine("1 降序  2 升序：");
    if (direction != "1" && direction != "2") return;
    const auto order = direction == "2" ? RankOrder::Asc : RankOrder::Desc;
    const auto metric = choice == "1" ? RankMetric::Total : RankMetric::Average;
    const auto ranked = buildClassRank(data_.students.inClasses({classId}), data_.grades, courseId, order, metric);

    data_.log.addlog(user_.id, "教师", "查询班级排名", classId);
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

void TeacherMenu::showClassStats() const {
    const string classId = selectClass("查询班级单科统计");
    if (classId.empty()) return;

    const CourseDetails* course = selectCourse("查询班级单科统计");
    if (!course) return;
    data_.log.addlog(user_.id, "教师", "查询班级单科统计", classId + " " + course->id);
    vector<int> scores;
    for (const auto* student : data_.students.inClasses({classId})) {
        const auto* grade = data_.grades.find(student->id, course->id);
        if (grade) scores.push_back(grade->score);
    }
    ClassStats stats;
    if (!calculateClassStats(scores, stats)) {
        cout << "该班该科暂无成绩。\n";
        return;
    }
    cout << classId << " " << data_.courses.label(course->id) << '\n'
         << "已录人数：" << stats.count << "  最高分：" << stats.highest << "  最低分：" << stats.lowest
         << fixed << setprecision(2) << "  平均分：" << stats.average << '\n'
         << "及格人数：" << stats.passCount << "  不及格人数：" << stats.failCount
         << "  及格率：" << stats.passRatePercent << "%\n";
}

void TeacherMenu::showClassDistribution() const {
    const string classId = selectClass("导出成绩分布");
    if (classId.empty()) return;

    const string choice = readLine("1 全部科目  2 单科  其他返回：");
    const auto students = data_.students.inClasses({classId});
    ScoreDistribution distribution;
    if (choice == "1") {
        distribution = buildAllDistribution(students, data_.grades);
    } else if (choice == "2") {
        const CourseDetails* course = selectCourse("导出成绩分布");
        if (!course) return;
        distribution = buildCourseDistribution(students, data_.grades, course->id);
    } else {
        return;
    }
    printDistribution(distribution);
    if (distribution.total == 0) {
        data_.log.addlog(user_.id, "教师", "查看成绩分布", classId + " 暂无成绩");
        return;
    }

    const auto folder = data_.directory / "exports" / "teachers" / fileKey(user_.id) / "charts";
    error_code error;
    fs::create_directories(folder, error);
    const auto output = folder / "score_distribution.html";
    if (!error) fs::copy_file(chartTemplate_, output, fs::copy_options::overwrite_existing, error);
    if (error || !exportDistributionJs(distribution, (folder / "distribution.js").string())) {
        cout << "图表文件导出失败，请检查模板和导出目录。\n";
        data_.log.addlog(user_.id, "教师", "导出成绩分布", "失败：" + classId + " 图表无法写入");
        return;
    }
    cout << "用浏览器打开：" << output.string() << '\n';
    data_.log.addlog(user_.id, "教师", "导出成绩分布", classId);
}

void TeacherMenu::importClassGrades() {
    if (hasClasses("批量导入成绩")) importGrades(classes_);
}

void TeacherMenu::exportReports() const {
    if (!hasClasses("导出所辖班级报表")) return;
    const auto folder = data_.directory / "exports" / "teachers" / fileKey(user_.id);
    ReportExporter exporter(data_.students, data_.grades, data_.courses, folder.string(), nullptr, classes_);
    const auto files = exporter.exportAll(nowStamp());
    for (const auto& file : files) cout << "已生成：" << file << '\n';
    string detail = "生成 " + to_string(files.size()) + " 份";
    if (files.size() != 4) {
        cout << "部分或全部报表生成失败，请检查导出目录。\n";
        detail += "，失败 " + to_string(4 - files.size()) + " 份";
    }
    data_.log.addlog(user_.id, "教师", "导出所辖班级报表", detail);
}

void TeacherMenu::searchGrades() const {
    if (!hasClasses("查询学生成绩")) return;
    const string key = readLine("学号或姓名（回车列出所辖班级全部成绩）：");
    if (!cin) return;

    const auto students = data_.students.search(key, classes_);
    if (students.empty()) cout << "所辖班级中没有匹配的学生。\n";
    for (const auto* student : students) printStudentGrades(*student);
    data_.log.addlog(user_.id, "教师", "查询学生成绩", "匹配 " + to_string(students.size()) + " 人");
}

}  // namespace sms
