#include "AccountAdmin.h"
#include "AdminTools.h"
#include "AppData.h"
#include "AuthService.h"
#include "ClassInfo.h"
#include "Common.h"
#include "Grade.h"
#include "GradeImporter.h"
#include "GradeMenus.h"
#include "InputValidation.h"
#include "OperationLog.h"
#include "ReportExporter.h"
#include "Student.h"
#include "UserRepository.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <utility>
#include <iostream>
#include <vector>

namespace {

namespace fs = std::filesystem;

int askChoice() {
    const std::string text = sms::readLine("请选择: ");
    if (!std::cin) return 0;
    int choice;
    return sms::parseIntInRange(text, 0, 12, choice) ? choice : -1;
}

void logOp(const sms::OperationLog& log, const std::string& id, const std::string& role,
           const std::string& action, const std::string& detail) {
    log.append(id, role, action, detail);
}

bool doLogin(sms::AuthService& auth, sms::Role role, sms::User& out,
             const sms::OperationLog& log) {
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
        logOp(log, id, sms::roleToChinese(role), "登录", "失败：" + r.message);
        return false;
    }
    out = r.user;
    std::cout << "登录成功，欢迎 " << out.name << "（" << sms::roleToChinese(out.role)
              << "）。\n";
    logOp(log, id, sms::roleToChinese(role), "登录", "成功");
    return true;
}

void changePasswordFlow(sms::AuthService& auth, const sms::User& me,
                        const sms::OperationLog& log) {
    std::cout << "\n---- 修改密码 ----\n";
    const std::string oldPwd = sms::readLine("原密码: ");
    const std::string newPwd = sms::readLine("新密码(≥6位，字母+数字): ");
    const std::string again = sms::readLine("确认新密码: ");
    if (newPwd != again) {
        std::cout << "两次输入的新密码不一致。\n";
        return;
    }
    std::string error;
    if (auth.changePassword(me.id, oldPwd, newPwd, error)) {
        std::cout << "密码修改成功，下次登录请使用新密码。\n";
        logOp(log, me.id, sms::roleToChinese(me.role), "修改密码", "成功");
    } else {
        std::cout << "修改失败：" << error << '\n';
        logOp(log, me.id, sms::roleToChinese(me.role), "修改密码", "失败：" + error);
    }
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
                 const sms::User& me, const sms::OperationLog& log,
                 const sms::GradeMenus& scores) {
    for (;;) {
        std::cout << "\n===== 学生界面 =====\n"
                  << "  1. 查看个人信息\n"
                  << "  2. 修改登录密码\n"
                  << "  3. 查看我的登录记录\n"
                  << "  4. 查询本人成绩和绩点\n"
                  << "  5. 查看本人的班级排名\n"
                  << "  6. 导出本人全科或单科成绩 TXT\n"
                  << "  0. 返回上级\n";
        const sms::Student* student = students.find(me.id);
        const int choice = askChoice();
        switch (choice) {
            case 1:
                showProfile(students, me);
                logOp(log, me.id, "学生", "查看个人信息", student ? "成功" : "档案缺失");
                break;
            case 2: changePasswordFlow(auth, me, log); break;
            case 3: showLoginHistory(auth, me); break;
            case 4:
            case 5:
            case 6:
                if (!student) {
                    std::cout << "档案缺失，请联系管理员补录。\n";
                } else {
                    if (choice == 4) scores.showStudentGrades(*student);
                    else if (choice == 5) scores.showStudentRank(*student);
                    else scores.exportStudentGrades(*student);
                    if (choice == 4 || choice == 5)
                        logOp(log, me.id, "学生", choice == 4 ? "查询个人成绩" : "查询个人排名", "本人");

                }
                break;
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

// 没有分配班级的教师无法访问学生资料或成绩。
bool teacherScope(const sms::ClassRepository& classes, const sms::User& me,
                  std::vector<std::string>& scope) {
    scope = classes.classesOfTeacher(me.id);
    return !scope.empty();
}

bool inScope(const std::vector<std::string>& scope, const std::string& classId) {
    return std::find(scope.begin(), scope.end(), classId) != scope.end();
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
                        const sms::User& me,
                        const sms::OperationLog& log) {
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

    if (!std::cin) return;
    if (!inScope(scope, updated.classId)) {
        std::cout << "目标班级不在你所辖班级内，请由管理员调整。\n";
        return;
    }
    std::string error;
    if (!sms::validateStudent(updated, error)) {
        std::cout << "保存失败：" << error << '\n';
        return;
    }
    auto pending = students;
    if (!pending.update(updated) || !pending.save()) {
        std::cout << "保存失败，请检查 data/students.txt 是否可写。\n";
        return;
    }
    students = std::move(pending);
    std::cout << "已保存。\n";
    logOp(log, me.id, sms::roleToChinese(me.role), "编辑学生信息", "学号 " + id);
}

void importGrades(sms::GradeRepository& grades, const sms::StudentRepository& students,
                  const sms::SubjectRepository& subjects, const sms::OperationLog& log,
                  const sms::User& me, const fs::path& dataDirectory,
                  const std::vector<std::string>& classIds = {});

void teacherMenu(sms::AuthService& auth, sms::StudentRepository& students,
                 const sms::ClassRepository& classes, const sms::User& me,
                 const sms::OperationLog& log, sms::GradeMenus& scores,
                 sms::GradeRepository& grades, const sms::SubjectRepository& subjects,
                 const fs::path& dataDirectory) {
    for (;;) {
        std::cout << "\n===== 教师界面 =====\n"
                  << "  1. 学生列表\n"
                  << "  2. 按学号/姓名检索学生\n"
                  << "  3. 编辑学生信息\n"
                  << "  4. 修改登录密码\n"
                  << "  5. 查看我的登录记录\n"
                  << "  6. 录入或修改学生成绩\n"
                  << "  7. 班级排名\n"
                  << "  8. 班级单科统计\n"
                  << "  9. 成绩分布（柱状图和饼图）\n"
                  << " 10. 批量导入所辖班级成绩\n"
                  << " 11. 导出所辖班级报表\n"
                  << " 12. 查询所辖班级成绩和绩点\n"
                  << "  0. 返回上级\n";
        const int choice = askChoice();
        switch (choice) {
            case 1:
                teacherListStudents(students, classes, me);
                logOp(log, me.id, "教师", "查看学生列表", "所辖班级");
                break;
            case 2:
                teacherSearchStudents(students, classes, me);
                logOp(log, me.id, "教师", "检索学生资料", "所辖班级");
                break;
            case 3: teacherEditStudent(students, classes, me, log); break;
            case 4: changePasswordFlow(auth, me, log); break;
            case 5: showLoginHistory(auth, me); break;
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12: {
                std::vector<std::string> scope;
                if (!teacherScope(classes, me, scope)) {
                    std::cout << "你尚未分配所辖班级，无法访问班级成绩。\n";
                    break;
                }
                if (choice == 6) scores.recordGrade(me, scope);
                else if (choice == 10) importGrades(grades, students, subjects, log, me, dataDirectory, scope);
                else if (choice == 11) scores.exportTeacherReports(me, scope);
                else if (choice == 12) {
                    const auto key = sms::readLine("学号或姓名（回车列出所辖班级全部成绩）：");
                    if (!std::cin) return;
                    const auto list = students.search(key, scope);
                    if (list.empty()) std::cout << "所辖班级中没有匹配的学生。\n";
                    for (const auto* student : list) scores.showStudentGrades(*student);
                    logOp(log, me.id, "教师", "查询学生成绩", "匹配 " + std::to_string(list.size()) + " 人");
                } else {
                    std::cout << "所辖班级：" << joinClasses(scope) << '\n';
                    const std::string cls = scope.size() == 1 ? scope.front()
                        : sms::readLine("请输入班级编号（回车取消）：");
                    if (cls.empty()) break;
                    if (!inScope(scope, cls)) {
                        std::cout << "该班级不在所辖范围内。\n";
                        logOp(log, me.id, "教师", "班级成绩访问拒绝", cls);
                    } else if (choice == 7) {
                        scores.showClassRank(cls);
                        logOp(log, me.id, "教师", "查询班级排名", cls);
                    } else if (choice == 8) {
                        scores.showClassStats(cls);
                        logOp(log, me.id, "教师", "查询班级单科统计", cls);
                    } else {
                        scores.showClassDistribution(me, cls);
                    }
                }
                break;
            }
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

void adminCreateAccount(sms::AccountAdmin& admin, const sms::OperationLog& log,
                        const sms::User& me) {
    std::cout << "\n---- 新增单个账号 ----\n";
    const std::string id = sms::readLine("账号（学号/工号，直接回车取消）: ");
    if (id.empty()) return;
    const std::string name = sms::readLine("姓名: ");
    const std::string roleChoice = sms::readLine("角色 1=学生 2=教师: ");
    if (roleChoice != "1" && roleChoice != "2") {
        std::cout << "角色只能选 1 或 2，已取消。\n";
        return;
    }
    const sms::Role role = (roleChoice == "2") ? sms::Role::Teacher : sms::Role::Student;
    std::string error;
    if (admin.create(id, name, role, error)) {
        std::cout << "已创建账号 " << id << "（" << sms::roleToChinese(role)
                  << "），初始密码：" << sms::AccountAdmin::initialPassword() << "\n";
        logOp(log, me.id, sms::roleToChinese(me.role), "新增账号",
              id + " " + name + " " + sms::roleToChinese(role));
    } else {
        std::cout << "创建失败：" << error << '\n';
    }
}

void adminBatchCreate(sms::AccountAdmin& admin, const sms::OperationLog& log,
                      const sms::User& me, const fs::path& dataDirectory) {
    std::cout << "\n---- 批量新增账号 ----\n";
    std::cout << "名单文件每行格式：id|name|role（role 可写 student/teacher 或 学生/教师）\n";
    const std::string def = (dataDirectory / "account_batch.txt").string();
    const std::string path = sms::readLine("名单文件路径 [" + def + "]: ");
    const sms::BatchResult r = admin.importFromFile(path.empty() ? def : path);

    std::cout << "\n批量导入结果：新增 " << r.added << " 个，失败 " << r.failed << " 个\n";
    const size_t showLimit = 10;
    for (size_t i = 0; i < r.errors.size() && i < showLimit; ++i)
        std::cout << "  - " << r.errors[i] << '\n';
    if (r.errors.size() > showLimit)
        std::cout << "  ...（还有 " << (r.errors.size() - showLimit) << " 条错误未显示）\n";
    if (r.added > 0)
        std::cout << "新增账号的初始密码均为：" << sms::AccountAdmin::initialPassword() << "\n";
    logOp(log, me.id, sms::roleToChinese(me.role), "批量新增账号",
          "新增 " + std::to_string(r.added) + " 失败 " + std::to_string(r.failed));
}

void adminRemoveAccount(sms::AccountAdmin& admin, const sms::OperationLog& log,
                        const sms::User& me) {
    std::cout << "\n---- 删除账号 ----\n";
    const std::string id = sms::readLine("要删除的账号（直接回车取消）: ");
    if (id.empty()) return;
    const std::string confirm = sms::readLine("确认删除账号 " + id + "？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    std::string error;
    if (admin.remove(id, error)) {
        std::cout << "已删除账号 " << id << "（学生档案保留，不会随之删除）。\n";
        logOp(log, me.id, sms::roleToChinese(me.role), "删除账号", id);
    } else {
        std::cout << "删除失败：" << error << '\n';
    }
}

void adminToggleAccount(sms::AccountAdmin& admin, const sms::OperationLog& log,
                        const sms::User& me) {
    std::cout << "\n---- 禁用/启用账号 ----\n";
    const std::string id = sms::readLine("要操作的账号（直接回车取消）: ");
    if (id.empty()) return;
    const sms::User* target = nullptr;
    for (const auto& x : admin.all())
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
    std::string error;
    if (admin.setActive(id, makeActive, error)) {
        std::cout << "已更新。\n";
        logOp(log, me.id, sms::roleToChinese(me.role),
              makeActive ? "启用账号" : "禁用账号", id);
    } else {
        std::cout << "操作失败：" << error << '\n';
    }
}

void adminResetOnePassword(sms::AccountAdmin& admin, const sms::OperationLog& log,
                           const sms::User& me) {
    std::cout << "\n---- 重置某个账号密码 ----\n";
    const std::string id = sms::readLine("账号（直接回车取消）: ");
    if (id.empty()) return;
    const std::string confirm = sms::readLine("确认把 " + id + " 的密码重置为初始密码？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    std::string error;
    if (admin.resetPassword(id, error)) {
        std::cout << "已重置，新密码：" << sms::AccountAdmin::initialPassword()
                  << "（已加盐哈希存储）。\n";
        logOp(log, me.id, sms::roleToChinese(me.role), "重置账号密码", id);
    } else {
        std::cout << "重置失败：" << error << '\n';
    }
}

void adminResetAllPasswords(sms::AccountAdmin& admin, const sms::OperationLog& log,
                            const sms::User& me) {
    std::cout << "\n---- 重置所有学生/教师密码 ----\n";
    const std::string confirm =
        sms::readLine("将重置全部学生、教师账号密码为初始密码，管理员账号不受影响。确认？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "已取消。\n";
        return;
    }
    const int n = admin.resetAllPasswords();
    if (n < 0) {
        std::cout << "重置未保存，请检查 users.txt。\n";
        return;
    }
    std::cout << "已重置 " << n << " 个账号，新密码：" << sms::AccountAdmin::initialPassword()
              << "\n";
    logOp(log, me.id, sms::roleToChinese(me.role), "重置全部账号密码",
          "重置 " + std::to_string(n) + " 个");
}

// ---------------- 进阶需求 1：批量导入 + 报表导出 ----------------

void importGrades(sms::GradeRepository& grades, const sms::StudentRepository& students,
                  const sms::SubjectRepository& subjects, const sms::OperationLog& log,
                  const sms::User& me, const fs::path& dataDirectory,
                  const std::vector<std::string>& classIds) {
    std::cout << "\n---- 批量导入成绩 ----\n";
    std::cout << "成绩文件每行格式：学号|课程编号或名称|成绩（0-100 整数），# 开头为注释。\n";
    const std::string def = (dataDirectory / "grade_import.txt").string();
    const std::string path = sms::readLine("成绩文件路径 [" + def + "]: ");
    const std::string used = path.empty() ? def : path;
    sms::GradeImporter importer(grades, students, subjects, classIds);
    const sms::GradeImportResult r = importer.importFromFile(used);

    std::cout << "\n批量导入结果：新增 " << r.added << " 条，更新 " << r.updated
              << " 条，失败 " << r.failed << " 条\n";
    const size_t showLimit = 10;
    for (size_t i = 0; i < r.errors.size() && i < showLimit; ++i)
        std::cout << "  - " << r.errors[i] << '\n';
    if (r.errors.size() > showLimit)
        std::cout << "  ...（还有 " << (r.errors.size() - showLimit) << " 条错误未显示）\n";
    logOp(log, me.id, sms::roleToChinese(me.role), "批量导入成绩",
          "新增 " + std::to_string(r.added) + " 更新 " + std::to_string(r.updated) +
              " 失败 " + std::to_string(r.failed) + " 文件 " + used);
}

void adminReportMenu(sms::ReportExporter& exporter, const sms::OperationLog& log,
                     const sms::User& me) {
    for (;;) {
        std::cout << "\n---- 导出报表 ----\n"
                  << "  1. 导出全部五类\n"
                  << "  2. 学生信息表\n"
                  << "  3. 全科成绩单\n"
                  << "  4. 排名表\n"
                  << "  5. 统计报表\n"
                  << "  6. 操作日志\n"
                  << "  0. 返回\n";
        const int choice = askChoice();
        if (choice == 0) return;
        if (choice < 1 || choice > 6) {
            std::cout << "无效选项。\n";
            continue;
        }

        const std::string stamp = sms::nowStamp();
        std::vector<std::string> paths;
        switch (choice) {
            case 1: paths = exporter.exportAll(stamp); break;
            case 2: {
                const std::string p = exporter.exportStudentInfo(stamp);
                if (!p.empty()) paths.push_back(p);
                break;
            }
            case 3: {
                const std::string p = exporter.exportGradeSheet(stamp);
                if (!p.empty()) paths.push_back(p);
                break;
            }
            case 4: {
                const std::string p = exporter.exportRanking(stamp);
                if (!p.empty()) paths.push_back(p);
                break;
            }
            case 5: {
                const std::string p = exporter.exportStatistics(stamp);
                if (!p.empty()) paths.push_back(p);
                break;
            }
            case 6: {
                const std::string p = exporter.exportLogs(stamp);
                if (!p.empty()) paths.push_back(p);
                break;
            }
            default: break;
        }
        if (paths.empty()) {
            std::cout << "导出失败：请检查 exports 目录是否可写。\n";
            logOp(log, me.id, sms::roleToChinese(me.role), "导出报表", "失败");
        } else {
            for (const auto& p : paths) std::cout << "已生成：" << p << '\n';
            logOp(log, me.id, sms::roleToChinese(me.role), "导出报表",
                  "生成 " + std::to_string(paths.size()) + " 个文件，时间戳 " + stamp);
        }
    }
}

struct AdminServices {
    sms::AccountAdmin& admin;
    sms::AuthService& auth;
    sms::GradeRepository& grades;
    sms::StudentRepository& students;
    sms::SubjectRepository& subjects;
    sms::ClassRepository& classes;
    sms::UserRepository& users;
    sms::ReportExporter& exporter;
    const sms::OperationLog& log;
    const fs::path& dataDirectory;

    bool reload() {
        if (!users.load() || !students.load() || !classes.load() ||
            !subjects.load() || !grades.load()) return false;
        for (const auto& grade : grades.all()) {
            if (!students.find(grade.studentId) || !subjects.contains(grade.subject)) {
                std::cerr << "scores.txt 引用了不存在的学号或课程编号。\n";
                return false;
            }
        }
        return true;
    }
};

bool adminMenu(AdminServices& svc, const sms::User& me) {
    for (;;) {
        std::cout << "\n===== 超级管理员界面 =====\n"
                  << "  1. 查看全部账号\n"
                  << "  2. 新增单个账号\n"
                  << "  3. 批量新增账号（名单文件）\n"
                  << "  4. 删除账号\n"
                  << "  5. 禁用/启用账号\n"
                  << "  6. 重置某个账号密码\n"
                  << "  7. 重置所有学生/教师密码\n"
                  << "  8. 批量导入成绩\n"
                  << "  9. 导出报表\n"
                  << " 10. 修改登录密码\n"
                  << " 11. 查看我的登录记录\n"
                  << " 12. 数据维护、日志和备份\n"
                  << "  0. 返回上级\n";
        switch (askChoice()) {
            case 1:
                adminListAccounts(svc.admin);
                logOp(svc.log, me.id, "管理员", "查看账号列表", "成功");
                break;
            case 2: adminCreateAccount(svc.admin, svc.log, me); break;
            case 3: adminBatchCreate(svc.admin, svc.log, me, svc.dataDirectory); break;
            case 4: adminRemoveAccount(svc.admin, svc.log, me); break;
            case 5: adminToggleAccount(svc.admin, svc.log, me); break;
            case 6: adminResetOnePassword(svc.admin, svc.log, me); break;
            case 7: adminResetAllPasswords(svc.admin, svc.log, me); break;
            case 8: importGrades(svc.grades, svc.students, svc.subjects, svc.log, me, svc.dataDirectory); break;
            case 9: adminReportMenu(svc.exporter, svc.log, me); break;
            case 10: changePasswordFlow(svc.auth, me, svc.log); break;
            case 11: showLoginHistory(svc.auth, me); break;
            case 12: {
                const bool restored = sms::runAdminTools(me, svc.dataDirectory.string(), std::cin, std::cout);
                if (!svc.reload()) return false;
                if (restored) return true;
                break;
            }
            case 0: return true;
            default: std::cout << "无效选项。\n"; break;
        }
    }
}

int runApplication(const fs::path& directory, const fs::path& chartTemplate) {
    if (!sms::prepareDataDirectory(directory)) {
        std::cerr << "无法准备数据文件，请检查课程、成绩和旧数据的格式与读写权限。\n";
        return 1;
    }
    const auto file = [&](const std::string& name) { return (directory / name).string(); };
    sms::UserRepository users(file("users.txt"));
    sms::StudentRepository students(file("students.txt"));
    sms::ClassRepository classes(file("classes.txt"));
    sms::GradeRepository grades(file("scores.txt"));
    sms::SubjectRepository subjects(file("courses.txt"));
    sms::OperationLog log(file("logs.txt"));
    sms::AuthService auth(users, file("login_records.txt"));
    sms::AccountAdmin admin(users);
    sms::ReportExporter exporter(students, grades, subjects, file("exports/admin"), &log);
    sms::GradeMenus gradeMenus(students, grades, subjects, log, directory / "exports", chartTemplate);
    AdminServices adminServices{admin, auth, grades, students, subjects, classes,
                               users, exporter, log, directory};

    if (!adminServices.reload()) {
        std::cerr << "加载数据失败，请检查 " << directory.string() << " 中的数据文件。\n";
        return 1;
    }
    if (users.all().empty()) {
        std::cout << "尚无账号，请先用 --init-admin 初始化，或用 --demo 启动演示。\n";
        return 0;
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
                if (doLogin(auth, sms::Role::Student, me, log))
                    studentMenu(auth, students, me, log, gradeMenus);
                break;
            case 2:
                if (doLogin(auth, sms::Role::Teacher, me, log))
                    teacherMenu(auth, students, classes, me, log, gradeMenus, grades, subjects, directory);
                break;
            case 3:
                if (doLogin(auth, sms::Role::Admin, me, log) && !adminMenu(adminServices, me)) {
                    std::cerr << "无法重载数据，请检查数据文件后重新启动。\n";
                    return 1;
                }
                break;
            case 0: std::cout << "再见。\n"; return 0;
            default: std::cout << "无效选项，请输入 0-3。\n"; break;
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    sms::initConsole();
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--help" || argc > 3 || (argc == 3 && mode != "--demo" && mode != "--init-admin") ||
        (mode.rfind("-", 0) == 0 && mode != "--demo" && mode != "--init-admin")) {
        std::cout << "用法：" << argv[0] << " [数据目录] | --demo [演示目录] | --init-admin [数据目录]\n";
        return mode == "--help" ? 0 : 1;
    }
    try {
        const fs::path chartTemplate = fs::absolute(argv[0]).parent_path() / "score_distribution.html";
        if (mode == "--init-admin") return sms::initAdministrator(argc == 3 ? argv[2] : "data") ? 0 : 1;
        if (mode == "--demo") {
            const fs::path directory = argc == 3 ? argv[2] : "demo-data";
            if (!sms::seedDemoData(directory)) {
                std::cerr << "无法创建演示数据，请使用空目录或之前使用过的演示目录。\n";
                return 1;
            }
            return runApplication(directory, chartTemplate);
        }
        return runApplication(mode.empty() ? "data" : mode, chartTemplate);
    } catch (const std::exception& error) {
        std::cerr << "程序无法继续：" << error.what() << '\n';
        return 1;
    }
}
