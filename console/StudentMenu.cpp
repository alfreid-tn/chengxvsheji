#include "StudentMenu.h"

#include "Common.h"
#include "GradeReview.h"
#include "MenuCommon.h"
#include "PersonalGradeExport.h"
#include "Ranking.h"

#include <iostream>

using namespace std;

namespace sms {

StudentMenu::StudentMenu(SchoolData& data, const User& student)
    : data_(data), student_(student) {}

void StudentMenu::run() {
    while (true) {
        showMenu();
        switch (askChoice()) {
            case 1: showProfile(); break;
            case 2: changePassword(data_, student_); break;
            case 3: showLoginHistory(data_, student_); break;
            case 4: showGrades(); break;
            case 5: showRank(); break;
            case 6: exportGrades(); break;
            case 7: runGradeReviewMenu(data_, student_); break;
            case 0: return;
            default: cout << "无效选项。\n"; break;
        }
    }
}

void StudentMenu::showMenu() const {
    cout << "\n===== 学生界面 =====\n"
         << "  1. 查看个人信息\n"
         << "  2. 修改登录密码\n"
         << "  3. 查看我的登录记录\n"
         << "  4. 查询本人成绩和绩点\n"
         << "  5. 查看本人的班级排名\n"
         << "  6. 导出本人全科或单科成绩 TXT\n"
         << "  7. 成绩复核申请\n"
         << "  0. 返回上级\n";
}

const Student* StudentMenu::findProfile() const {
    const Student* profile = data_.students.find(student_.id);
    if (!profile) cout << "档案缺失，请联系管理员补录。\n";
    return profile;
}

void StudentMenu::showProfile() const {
    cout << "\n---- 个人信息（只读）----\n";
    const Student* s = findProfile();
    if (!s) {
        data_.log.addlog(student_.id, "学生", "查看个人信息", "失败：档案缺失");
        return;
    }
    cout << "学号  : " << s->id << "\n"
              << "姓名  : " << s->name << "\n"
              << "性别  : " << s->gender << "\n"
              << "年级  : " << s->grade << "\n"
              << "班级  : " << s->classId << "\n"
              << "联系方式: " << s->phone << "\n";
    data_.log.addlog(student_.id, "学生", "查看个人信息", "成功");
}

void StudentMenu::showGrades() const {
    const Student* profile = findProfile();
    if (!profile) {
        data_.log.addlog(student_.id, "学生", "查询个人成绩", "失败：档案缺失");
        return;
    }

    printStudentGrades(data_, *profile);
    data_.log.addlog(student_.id, "学生", "查询个人成绩", "本人");
}

void StudentMenu::showRank() const {
    const Student* profile = findProfile();
    if (!profile) {
        data_.log.addlog(student_.id, "学生", "查询个人排名", "失败：档案缺失");
        return;
    }
    const auto classmates = data_.students.inClasses({profile->classId});
    const string choice = readLine("1 总分  2 平均分  3 单科  其他返回：");
    string courseId;
    if (choice == "3") {
        const CourseDetails* course = selectCourse(data_, student_, "查询个人排名");
        if (!course) return;
        courseId = course->id;
    } else if (choice != "1" && choice != "2") {
        return;
    }
    const auto metric = choice == "1" ? RankMetric::Total : RankMetric::Average;
    const auto ranked = buildClassRank(classmates, data_.grades, courseId, RankOrder::Desc, metric);
    data_.log.addlog(student_.id, "学生", "查询个人排名", "本人");
    for (const auto& entry : ranked) {
        if (entry.student->id == profile->id) {
            cout << "我的班级排名：第 " << entry.rank << " 名（共 " << ranked.size()
                 << " 人有成绩）\n";
            return;
        }
    }
    cout << "暂无个人排名。\n";
}

void StudentMenu::exportGrades() const {
    if (!findProfile()) {
        data_.log.addlog(student_.id, "学生", "导出个人成绩", "失败：档案缺失");
        return;
    }

    // 1. 选择导出范围
    cout << "1 导出全部  2 导出单科  其他返回：";
    string choice;
    getline(cin, choice);

    string courseId;
    if (choice == "2") {
        const CourseDetails* course = selectCourse(data_, student_, "导出个人成绩");
        if (course == nullptr) return;
        courseId = course->id;
    } else if (choice != "1") {
        return;
    }

    // 2. 收集本人成绩
    vector<PersonalGradeRow> rows;
    for (const auto* grade : data_.grades.byStudent(student_.id)) {
        const CourseDetails* course = data_.courses.find(grade->subject);

        PersonalGradeRow row;
        row.studentId = student_.id;
        row.courseId = grade->subject;
        if (course) {
            row.courseName = course->name;
        } else {
            row.courseName = grade->subject;
        }
        row.score = grade->score;
        rows.push_back(row);
    }

    // 3. 拼路径
    namespace fs = filesystem;
    fs::path base = data_.directory / "exports" / "students";
    fs::path folder = base / fileKey(student_.id);

    string fileName;
    if (courseId.empty()) {
        fileName = "all.txt";
    } else {
        fileName = "course-" + fileKey(courseId) + ".txt";
    }
    fs::path file = folder / fileName;

    // 4. 建目录
    error_code error;
    fs::create_directories(folder, error);
    if (error) {
        cout << "无法创建导出目录。\n";
        data_.log.addlog(student_.id, "学生", "导出个人成绩", "失败：无法创建导出目录");
        return;
    }

    // 5. 写文件
    string message;
    if (!exportPersonalGrades(rows, student_.id, courseId, file.string(), message)) {
        cout << message << '\n';
        data_.log.addlog(student_.id, "学生", "导出个人成绩", "失败：" + message);
        return;
    }

    cout << "已导出：" << file.string() << '\n';
    data_.log.addlog(student_.id, "学生", "导出个人成绩",
                     courseId.empty() ? "全部科目" : courseId);
}

}  // namespace sms
