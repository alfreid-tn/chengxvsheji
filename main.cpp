#include "AccountAdmin.h"
#include "AuthService.h"
#include "ClassInfo.h"
#include "Common.h"
#include "Student.h"
#include "UserRepository.h"

#include <algorithm>
#include <iostream>
#include <vector>

namespace {

int askChoice() {
    const std::string s = sms::readLine("请选择: ");
    if (s.empty()) return -1;
    try {
        return std::stoi(s);
    } catch (...) {
        return -1;  // 非数字输入不崩溃，回到上级菜单
    }
}

bool doLogin(sms::AuthService& auth, sms::Role role, sms::User& out) {
    std::cout << "\n---- " << sms::roleToChinese(role) << "登录 ----\n";
    const std::string id = sms::readLine("账号(学号/工号): ");
    const std::string pwd = sms::readLine("密码: ");
    if (id.empty() || pwd.empty()) {
        std::cout << "账号和密码不能为空。\n";
        return false;
    }
    const sms::LoginResult r = auth.login(id, pwd, role);
    if (!r.ok) {
        std::cout << "登录失败：" << r.message << '\n';
        return false;
    }
    out = r.user;
    std::cout << "登录成功，欢迎 " << out.name << "（" << sms::roleToChinese(out.role)
              << "）。\n";
    return true;
}

void changePasswordFlow(sms::AuthService& auth, const sms::User& me) {
    std::cout << "\n---- 修改密码 ----\n";
    const std::string oldPwd = sms::readLine("原密码: ");
    const std::string newPwd = sms::readLine("新密码(≥6位，字母+数字): ");
    const std::string again = sms::readLine("确认新密码: ");
    if (newPwd != again) {
        std::cout << "两次输入的新密码不一致。\n";
        return;
    }
    std::string error;
    if (auth.changePassword(me.id, oldPwd, newPwd, error))
        std::cout << "密码修改成功，下次登录请使用新密码。\n";
    else
        std::cout << "修改失败：" << error << '\n';
}

void showLoginHistory(sms::AuthService& auth, const sms::User& me) {
    const auto records = auth.loginHistory(me.id);
    std::cout << "\n---- 我的登录记录（共 " << records.size() << " 条，最新在前）----\n";
    if (records.empty()) {
        std::cout << "暂无记录。\n";
        return;
    }
    for (const auto& r : records) {
        std::cout << r.time << "  " << (r.success ? "成功" : "失败") << "\n";
    }
}

void showProfile(const sms::StudentRepository& students, const sms::User& me) {
    const sms::Student* s = students.find(me.id);
    std::cout << "\n---- 个人信息（只读）----\n";
    if (!s) {
        std::cout << "档案缺失，请联系管理员补录。\n";
        return;
    }
    std::cout << "学号  : " << s->id << "\n"
              << "姓名  : " << s->name << "\n"
              << "性别  : " << s->gender << "\n"
              << "年级  : " << s->grade << "\n"
              << "班级  : " << s->classId << "\n"
              << "联系方式: " << s->phone << "\n";
}

void studentMenu(sms::AuthService& auth, sms::StudentRepository& students,
                 const sms::User& me) {
    for (;;) {
        std::cout << "\n===== 学生界面 =====\n"
                  << "  1. 查看个人信息\n"
                  << "  2. 修改登录密码\n"
                  << "  3. 查看我的登录记录\n"
                  << "  0. 返回上级\n";
        switch (askChoice()) {
            case 1: showProfile(students, me); break;
            case 2: changePasswordFlow(auth, me); break;
            case 3: showLoginHistory(auth, me); break;
            case 0: return;
            default: std::cout << "无效选项。\n"; break;
        }
    }
}

// ---------------- 通用展示 ----------------

std::string joinClasses(const std::vector<std::string>& classes) {
    if (classes.empty()) return "未分配";
    std::string out;
    for (size_t i = 0; i < classes.size(); ++i) {
        if (i) out += "、";
        out += classes[i];
    }
    return out;
}

void printStudents(const std::vector<const sms::Student*>& list) {
    std::cout << "共 " << list.size() << " 条\n";
    if (list.empty()) return;
    std::cout << "学号\t姓名\t性别\t年级\t班级\t联系方式\n";
    for (const auto* s : list) {
        std::cout << s->id << '\t' << s->name << '\t' << s->gender << '\t'
                  << s->grade << '\t' << s->classId << '\t' << s->phone << '\n';
    }
}

// 取教师的所辖班级；返回 false 表示已配置班级表但该教师没有分配班级
bool teacherScope(const sms::ClassRepository& classes, const sms::User& me,
                  std::vector<std::string>& scope) {
    scope = classes.classesOfTeacher(me.id);
    return !classes.hasMapping() || !scope.empty();
}

bool inScope(const std::vector<std::string>& scope, const std::string& classId) {
    return scope.empty() ||
           std::find(scope.begin(), scope.end(), classId) != scope.end();
}

std::string readField(const std::string& label, const std::string& current) {
    const std::string v = sms::readLine(label + " [" + current + "]: ");
    return v.empty() ? current : v;  // 直接回车 = 保持原值
}

// ---------------- 教师需求 2：学生信息管理 ----------------

void teacherListStudents(sms::StudentRepository& students,
                         const sms::ClassRepository& classes,
                         const sms::User& me) {
    std::vector<std::string> scope;
    if (!teacherScope(classes, me, scope)) {
        std::cout << "你尚未在所辖班级表中被分配班级，无法查看学生。\n";
        return;
    }
    std::cout << "\n---- 学生列表（所辖班级：" << joinClasses(scope) << "）----\n";
    if (scope.empty())
        std::cout << "提示：classes.txt 尚未配置，当前显示全部学生。\n";
    printStudents(students.inClasses(scope));
}

void teacherSearchStudents(sms::StudentRepository& students,
                           const sms::ClassRepository& classes,
                           const sms::User& me) {
    std::vector<std::string> scope;
    if (!teacherScope(classes, me, scope)) {
        std::cout << "你尚未被分配所辖班级，无法检索学生。\n";
        return;
    }
    const std::string key = sms::readLine("关键字（学号或姓名的一部分，直接回车显示全部）: ");
    std::cout << "\n---- 检索结果（所辖班级：" << joinClasses(scope) << "）----\n";
    printStudents(students.search(key, scope));
}

void teacherEditStudent(sms::StudentRepository& students,
                        const sms::ClassRepository& classes,
                        const sms::User& me) {
    std::vector<std::string> scope;
    if (!teacherScope(classes, me, scope)) {
        std::cout << "你尚未被分配所辖班级，无法编辑学生。\n";
        return;
    }
    const std::string id = sms::readLine("要编辑的学生学号（直接回车取消）: ");
    if (id.empty()) return;

    sms::Student* s = students.find(id);
    if (!s) {
        std::cout << "未找到学号 " << id << " 的学生档案。\n";
        return;
    }
    if (!inScope(scope, s->classId)) {
        std::cout << "该学生（" << s->classId << "）不在你所辖班级内，无权编辑。\n";
        return;
    }

    std::cout << "\n当前信息：\n";
    std::cout << "学号  : " << s->id << "（不可改）\n"
              << "姓名  : " << s->name << "\n"
              << "性别  : " << s->gender << "\n"
              << "年级  : " << s->grade << "\n"
              << "班级  : " << s->classId << "\n"
              << "联系方式: " << s->phone << "\n";
    std::cout << "逐项输入新值，直接回车表示保持原值。\n";

    sms::Student updated = *s;
    updated.name = readField("姓名", s->name);
    updated.gender = readField("性别(男/女)", s->gender);
    updated.grade = readField("年级", s->grade);
    updated.classId = readField("班级", s->classId);
    updated.phone = readField("联系方式", s->phone);

    std::string error;
    if (!sms::validateStudent(updated, error)) {
        std::cout << "保存失败：" << error << '\n';
        return;
    }
    if (!students.update(updated) || !students.save()) {
        std::cout << "保存失败，请检查 data/students.txt 是否可写。\n";
        return;
    }
    std::cout << "已保存。\n";
}

void teacherMenu(sms::AuthService& auth, sms::StudentRepository& students,
                 const sms::ClassRepository& classes, const sms::User& me) {
    for (;;) {
        std::cout << "\n===== 教师界面 =====\n"
                  << "  1. 学生列表\n"
                  << "  2. 按学号/姓名检索学生\n"
                  << "  3. 编辑学生信息\n"
                  << "  4. 修改登录密码\n"
                  << "  5. 查看我的登录记录\n"
                  << "  0. 返回上级\n";
        switch (askChoice()) {
            case 1: teacherListStudents(students, classes, me); break;
            case 2: teacherSearchStudents(students, classes, me); break;
            case 3: teacherEditStudent(students, classes, me); break;
            case 4: changePasswordFlow(auth, me); break;
            case 5: showLoginHistory(auth, me); break;
            case 0: return;
            default: std::cout << "无效选项。\n"; break;
        }
    }
}

// ---------------- 管理员需求 1：全局账号管理 ----------------

void adminListAccounts(sms::AccountAdmin& admin) {
    const auto& all = admin.all();
    std::cout << "\n---- 全部账号（共 " << all.size() << " 个）----\n";
    std::cout << "账号\t姓名\t角色\t状态\t建号时间\n";
    for (const auto& u : all) {
        std::cout << u.id << '\t' << u.name << '\t' << sms::roleToChinese(u.role)
                  << '\t' << (u.active ? "正常" : "已禁用") << '\t' << u.createdAt << '\n';
    }
}

void adminCreateAccount(sms::AccountAdmin& admin) {
    std::cout << "\n---- 新增单个账号 ----\n";
    const std::string id = sms::readLine("账号（学号/工号，直接回车取消）: ");
    if (id.empty()) return;
    const std::string name = sms::readLine("姓名: ");
    const std::string roleChoice = sms::readLine("角色 1=学生 2=教师: ");
    const sms::Role role = (roleChoice == "2") ? sms::Role::Teacher : sms::Role::Student;
    if (roleChoice != "1" && roleChoice != "2") {
        std::cout << "角色只能选 1 或 2，已取消。\n";
        return;
    }
    std::string error;
    if (admin.create(id, name, role, error))
        std::cout << "已创建账号 " << id << "（" << sms::roleToChinese(role)
                  << "），初始密码：" << sms::AccountAdmin::initialPassword() << "\n";
    else
        std::cout << "创建失败：" << error << '\n';
}

void adminBatchCreate(sms::AccountAdmin& admin) {
    std::cout << "\n---- 批量新增账号 ----\n";
    std::cout << "名单文件每行格式：id|name|role（role 可写 student/teacher 或 学生/教师）\n";
    const std::string def = sms::resolveDataPath("account_batch.txt");
    const std::string path =
        sms::readLine("名单文件路径 [" + def + "]: ");
    const sms::BatchResult r = admin.importFromFile(path.empty() ? def : path);

    std::cout << "\n批量导入结果：新增 " << r.added << " 个，失败 " << r.failed << " 个\n";
    const size_t showLimit = 10;
    for (size_t i = 0; i < r.errors.size() && i < showLimit; ++i)
        std::cout << "  - " << r.errors[i] << '\n';
    if (r.errors.size() > showLimit)
        std::cout << "  ...（还有 " << (r.errors.size() - showLimit) << " 条错误未显示）\n";
    if (r.added > 0)
        std::cout << "新增账号的初始密码均为：" << sms::AccountAdmin::initialPassword() << "\n";
}

void adminRemoveAccount(sms::AccountAdmin& admin) {
    std::cout << "\n---- 删除账号 ----\n";
    const std::string id = sms::readLine("要删除的账号（直接回车取消）: ");
    if (id.empty()) return;
    const std::string confirm = sms::readLine("确认删除账号 " + id + "？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    std::string error;
    if (admin.remove(id, error))
        std::cout << "已删除账号 " << id << "（学生档案保留，不会随之删除）。\n";
    else
        std::cout << "删除失败：" << error << '\n';
}

void adminToggleAccount(sms::AccountAdmin& admin) {
    std::cout << "\n---- 禁用/启用账号 ----\n";
    const std::string id = sms::readLine("要操作的账号（直接回车取消）: ");
    if (id.empty()) return;
    // 通过仓库查当前状态
    std::string error;
    const auto& all = admin.all();
    const sms::User* target = nullptr;
    for (const auto& x : all)
        if (x.id == id) target = &x;
    if (!target) {
        std::cout << "账号不存在：" << id << '\n';
        return;
    }
    const bool makeActive = !target->active;
    std::cout << "账号 " << id << " 当前：" << (target->active ? "正常" : "已禁用")
              << "，将改为：" << (makeActive ? "正常" : "已禁用") << '\n';
    const std::string confirm = sms::readLine("确认？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    if (admin.setActive(id, makeActive, error))
        std::cout << "已更新。\n";
    else
        std::cout << "操作失败：" << error << '\n';
}

void adminResetOnePassword(sms::AccountAdmin& admin) {
    std::cout << "\n---- 重置某个账号密码 ----\n";
    const std::string id = sms::readLine("账号（直接回车取消）: ");
    if (id.empty()) return;
    const std::string confirm = sms::readLine("确认把 " + id + " 的密码重置为初始密码？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    std::string error;
    if (admin.resetPassword(id, error))
        std::cout << "已重置，新密码：" << sms::AccountAdmin::initialPassword()
                  << "（已加盐哈希存储）。\n";
    else
        std::cout << "重置失败：" << error << '\n';
}

void adminResetAllPasswords(sms::AccountAdmin& admin) {
    std::cout << "\n---- 重置所有学生/教师密码 ----\n";
    const std::string confirm =
        sms::readLine("将重置全部学生、教师账号密码为初始密码，管理员账号不受影响。确认？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    const int n = admin.resetAllPasswords();
    std::cout << "已重置 " << n << " 个账号，新密码：" << sms::AccountAdmin::initialPassword()
              << "\n";
}

void adminMenu(sms::AuthService& auth, sms::AccountAdmin& admin,
               const sms::User& me) {
    for (;;) {
        std::cout << "\n===== 超级管理员界面 =====\n"
                  << "  1. 查看全部账号\n"
                  << "  2. 新增单个账号\n"
                  << "  3. 批量新增账号（名单文件）\n"
                  << "  4. 删除账号\n"
                  << "  5. 禁用/启用账号\n"
                  << "  6. 重置某个账号密码\n"
                  << "  7. 重置所有学生/教师密码\n"
                  << "  8. 修改登录密码\n"
                  << "  9. 查看我的登录记录\n"
                  << "  0. 返回上级\n";
        switch (askChoice()) {
            case 1: adminListAccounts(admin); break;
            case 2: adminCreateAccount(admin); break;
            case 3: adminBatchCreate(admin); break;
            case 4: adminRemoveAccount(admin); break;
            case 5: adminToggleAccount(admin); break;
            case 6: adminResetOnePassword(admin); break;
            case 7: adminResetAllPasswords(admin); break;
            case 8: changePasswordFlow(auth, me); break;
            case 9: showLoginHistory(auth, me); break;
            case 0: return;
            default: std::cout << "无效选项。\n"; break;
        }
    }
}

}  // namespace

int main() {
    sms::initConsole();

    sms::UserRepository users(sms::resolveDataPath("users.txt"));
    sms::StudentRepository students(sms::resolveDataPath("students.txt"));
    sms::ClassRepository classes(sms::resolveDataPath("classes.txt"));
    sms::AuthService auth(users, sms::resolveDataPath("login_records.txt"));
    sms::AccountAdmin admin(users);

    users.load();
    students.load();
    classes.load();
    if (users.all().empty()) {
        std::cout << "警告：data/users.txt 为空或不存在，请先导入初始账号。\n";
    }

    for (;;) {
        std::cout << "\n===== 学生成绩管理系统 =====\n"
                  << "  1. 学生登录\n"
                  << "  2. 教师登录\n"
                  << "  3. 管理员登录\n"
                  << "  0. 退出\n";
        sms::User me;
        switch (askChoice()) {
            case 1:
                if (doLogin(auth, sms::Role::Student, me)) studentMenu(auth, students, me);
                break;
            case 2:
                if (doLogin(auth, sms::Role::Teacher, me))
                    teacherMenu(auth, students, classes, me);
                break;
            case 3:
                if (doLogin(auth, sms::Role::Admin, me)) adminMenu(auth, admin, me);
                break;
            case 0: std::cout << "再见。\n"; return 0;
            default: std::cout << "无效选项，请输入 0-3。\n"; break;
        }
    }
}
