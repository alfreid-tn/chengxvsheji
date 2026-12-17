#include "MenuCommon.h"

#include "Common.h"
#include "GradeImporter.h"

#include <iomanip>
#include <iostream>

using namespace std;

namespace sms {

int askChoice(int maxChoice) {
    const string text = readLine("请选择: ");
    if (!cin) return 0;
    int choice;
    return parseIntInRange(text, 0, maxChoice, choice) ? choice : -1;
}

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

void changePassword(SchoolData& data, const User& me) {
    cout << "\n---- 修改密码 ----\n";
    const string oldPwd = readLine("原密码: ");
    const string newPwd = readLine("新密码(≥6位，字母+数字): ");
    const string again = readLine("确认新密码: ");
    if (!cin) return;
    if (newPwd != again) {
        cout << "两次输入的新密码不一致。\n";
        data.log.addlog(me.id, roleToChinese(me.role), "修改密码", "失败：两次新密码不一致");
        return;
    }
    string error;
    if (data.auth.changePassword(me.id, oldPwd, newPwd, error)) {
        cout << "密码修改成功，下次登录请使用新密码。\n";
        data.log.addlog(me.id, roleToChinese(me.role), "修改密码", "成功");
    } else {
        cout << "修改失败：" << error << '\n';
        data.log.addlog(me.id, roleToChinese(me.role), "修改密码", "失败：" + error);
    }
}

void showLoginHistory(SchoolData& data, const User& me) {
    const auto records = data.auth.loginHistory(me.id);
    data.log.addlog(me.id, roleToChinese(me.role), "查看个人登录记录",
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

const CourseDetails* selectCourse(const SchoolData& data, const User& actor, const string& action) {
    const SubjectRepository& courses = data.courses;
    for (const auto& id : courses.all()) cout << "  " << courses.label(id) << '\n';
    if (courses.all().empty()) {
        cout << "暂无课程，请联系管理员添加。\n";
        data.log.addlog(actor.id, roleToChinese(actor.role), action, "失败：暂无课程");
        return nullptr;
    }
    const string choice = readLine("课程编号（回车取消）：");
    if (choice.empty()) return nullptr;
    const CourseDetails* course = courses.find(choice);
    if (!course) {
        cout << "找不到课程，或课程名称重复，请输入课程编号。\n";
        data.log.addlog(actor.id, roleToChinese(actor.role), action,
                        "失败：课程不存在或名称不唯一，输入 " + choice);
    }
    return course;
}

static double scoreToGpa(int score) {
    if (score < 60) return 0.0;
    return (score - 60) / 10.0;
}

void printStudentGrades(const SchoolData& data, const Student& student) {
    int total = 0, count = 0;
    double credits = 0, points = 0;
    cout << "学号 " << student.id << "  姓名 " << student.name << '\n';
    cout << fixed << setprecision(2);
    for (const auto& id : data.courses.all()) {
        cout << data.courses.label(id) << "：";
        const auto* grade = data.grades.find(student.id, id);
        if (!grade) {
            cout << "未录入\n";
            continue;
        }
        const double credit = data.courses.find(id)->credit;
        const double gpa = scoreToGpa(grade->score);
        cout << grade->score << "（绩点 " << gpa << "）\n";
        total += grade->score;
        ++count;
        credits += credit;
        points += gpa * credit;
    }
    if (!count) cout << "暂无已录入成绩。\n";
    else {
        cout << "总分：" << total << "  平均分：" << static_cast<double>(total) / count
             << "  加权绩点：" << (credits > 0 ? points / credits : 0) << '\n';
    }
}

void importGrades(SchoolData& data, const User& me, const vector<string>& classIds) {
    cout << "\n---- 批量导入成绩 ----\n";
    cout << "成绩文件每行格式：学号|课程编号或名称|成绩（0-100 整数），# 开头为注释。\n";
    const string def = (data.directory / "grade_import.txt").string();
    const string path = readLine("成绩文件路径 [" + def + "]: ");
    if (!cin) return;
    const string used = path.empty() ? def : path;
    GradeImporter importer(data.grades, data.students, data.courses, classIds);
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
    data.log.addlog(me.id, roleToChinese(me.role), "批量导入成绩", detail);
}

// 账号可含中文或标点，转成固定安全字符后再用作目录名。
string fileKey(const string& id) {
    const string digits = "0123456789abcdef";
    string result;
    for (unsigned char ch : id) {
        result += digits[ch / 16];
        result += digits[ch % 16];
    }
    return result;
}

}  // namespace sms
