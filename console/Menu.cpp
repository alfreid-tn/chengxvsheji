#include "Menu.h"

#include "Common.h"
#include "GradeReview.h"

#include <iomanip>
#include <iostream>

using namespace std;

namespace sms {

bool login(SchoolData& data, Role role, User& user) {
    cout << "\n---- " << roleToChinese(role) << "登录 ----\n";
    const string id = readLine("账号(学号/工号): ");
    const string pwd = readLine("密码: ");
    if (!cin) return false;
    if (id.empty() || pwd.empty()) {
        cout << "账号和密码不能为空。\n";
        data.log.addlog(id, roleToChinese(role), "登录", "失败：账号或密码为空");
        return false;
    }
    const LoginResult r = data.auth.login(id, pwd, role);
    if (!r.ok) {
        cout << "登录失败：" << r.message << '\n';
        data.log.addlog(id, roleToChinese(role), "登录", "失败：" + r.message);
        return false;
    }
    user = r.user;
    cout << "登录成功，欢迎 " << user.name << "（" << roleToChinese(user.role)
              << "）。\n";
    data.log.addlog(id, roleToChinese(role), "登录", "成功");
    return true;
}

Menu::Menu(SchoolData& data, const User& user)
    : data_(data), user_(user) {}

bool Menu::run() {
    while (true) {
        showMenu();
        const int choice = askChoice(13);
        if (choice == 0) return true;
        if (!handleChoice(choice)) return false;
    }
}

void Menu::changePassword() {
    cout << "\n---- 修改密码 ----\n";
    const string oldPwd = readLine("原密码: ");
    const string newPwd = readLine("新密码(≥6位，字母+数字): ");
    const string again = readLine("确认新密码: ");
    if (!cin) return;
    if (newPwd != again) {
        cout << "两次输入的新密码不一致。\n";
        data_.log.addlog(user_.id, roleToChinese(user_.role), "修改密码", "失败：两次新密码不一致");
        return;
    }
    string error;
    if (data_.auth.changePassword(user_.id, oldPwd, newPwd, error)) {
        cout << "密码修改成功，下次登录请使用新密码。\n";
        data_.log.addlog(user_.id, roleToChinese(user_.role), "修改密码", "成功");
    } else {
        cout << "修改失败：" << error << '\n';
        data_.log.addlog(user_.id, roleToChinese(user_.role), "修改密码", "失败：" + error);
    }
}

void Menu::showLoginHistory() {
    const auto records = data_.auth.loginHistory(user_.id);
    data_.log.addlog(user_.id, roleToChinese(user_.role), "查看个人登录记录",
                    "成功：共 " + to_string(records.size()) + " 条");
    cout << "\n---- 我的登录记录（共 " << records.size() << " 条，最新在前）----\n";
    if (records.empty()) {
        cout << "暂无记录。\n";
        return;
    }
    for (const auto& r : records) {
        cout << r.time << "  " << (r.success ? "成功" : "失败") << "\n";
    }
}

void Menu::openGradeReview() {
    runGradeReviewMenu(data_, user_);
}

const CourseDetails* Menu::selectCourse(const string& action) const {
    const SubjectRepository& courses = data_.courses;
    for (const auto& id : courses.all()) cout << "  " << courses.label(id) << '\n';
    if (courses.all().empty()) {
        cout << "暂无课程，请联系管理员添加。\n";
        data_.log.addlog(user_.id, roleToChinese(user_.role), action, "失败：暂无课程");
        return nullptr;
    }
    const string choice = readLine("课程编号（回车取消）：");
    if (choice.empty()) return nullptr;
    const CourseDetails* course = courses.find(choice);
    if (!course) {
        cout << "找不到课程，或课程名称重复，请输入课程编号。\n";
        data_.log.addlog(user_.id, roleToChinese(user_.role), action,
                        "失败：课程不存在或名称不唯一，输入 " + choice);
    }
    return course;
}

// 按学校的百分制成绩区间换算绩点。
static double scoreToGpa(int score) {
    if (score > 100) return 0.0;
    if (score >= 90) return 4.0;
    if (score >= 85) return 3.7;
    if (score >= 81) return 3.3;
    if (score >= 78) return 3.0;
    if (score >= 75) return 2.7;
    if (score >= 71) return 2.3;
    if (score >= 68) return 2.0;
    if (score >= 65) return 1.7;
    if (score >= 61) return 1.3;
    if (score == 60) return 1.0;
    return 0.0;
}

void Menu::printStudentGrades(const Student& student) const {
    int total = 0, count = 0;
    double credits = 0, points = 0;
    cout << "学号 " << student.id << "  姓名 " << student.name << '\n';
    cout << fixed << setprecision(2);
    for (const auto& id : data_.courses.all()) {
        cout << data_.courses.label(id) << "：";
        const auto* grade = data_.grades.find(student.id, id);
        if (!grade) {
            cout << "未录入\n";
            continue;
        }
        const double credit = data_.courses.find(id)->credit;
        cout << grade->score << '\n';
        total += grade->score;
        ++count;
        credits += credit;
        points += scoreToGpa(grade->score) * credit;
    }
    if (!count) cout << "暂无已录入成绩。\n";
    else {
        cout << "总分：" << total << "  平均分：" << static_cast<double>(total) / count
             << "  总绩点：" << (credits > 0 ? points / credits : 0) << '\n';
    }
}

void Menu::importGrades(const vector<string>& classIds) {
    cout << "\n---- 批量导入成绩 ----\n";
    cout << "成绩文件每行格式：学号|课程编号或名称|成绩（0-100 整数），# 开头为注释。\n";
    const string def = (data_.directory / "grade_import.txt").string();
    const string path = readLine("成绩文件路径 [" + def + "]: ");
    if (!cin) return;
    const string used = path.empty() ? def : path;
    GradeImporter importer(data_.grades, data_.students, data_.courses, classIds);
    const GradeImportResult r = importer.importFromFile(used);

    cout << "\n批量导入结果：新增 " << r.added << " 条，更新 " << r.updated
              << " 条，失败 " << r.failed << " 条\n";
    const size_t showLimit = 10;
    for (size_t i = 0; i < r.errors.size() && i < showLimit; ++i)
        cout << "  - " << r.errors[i] << '\n';
    if (r.errors.size() > showLimit)
        cout << "  ...（还有 " << (r.errors.size() - showLimit) << " 条错误未显示）\n";
    string detail = "新增 " + to_string(r.added) + " 更新 " + to_string(r.updated)
                    + " 失败 " + to_string(r.failed) + " 文件 " + used;
    if (!r.errors.empty()) detail += "；错误：" + r.errors.front();
    data_.log.addlog(user_.id, roleToChinese(user_.role), "批量导入成绩", detail);
}

}  // namespace sms
