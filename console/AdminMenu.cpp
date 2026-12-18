#include "AdminMenu.h"

#include "AdminTools.h"
#include "Common.h"
#include "ReportExporter.h"

#include <iostream>

using namespace std;

namespace sms {

AdminMenu::AdminMenu(SchoolData& data, const User& admin)
    : Menu(data, admin), accounts_(data.users) {}

bool AdminMenu::handleChoice(int choice) {
    switch (choice) {
        case 1: listAccounts(); break;
        case 2: addAccount(); break;
        case 3: importAccounts(); break;
        case 4: removeAccount(); break;
        case 5: toggleAccount(); break;
        case 6: resetPassword(); break;
        case 7: resetAllPasswords(); break;

        case 8: {
            runAdminTools(user_, data_.directory.string(), data_.log, cin, cout);
            if (!data_.load()) return false;
            break;
        }
        case 9: importGrades(); break;
        case 10: openGradeReview(); break;

        case 11: exportReports(); break;
        case 12: changePassword(); break;
        case 13: showLoginHistory(); break;
        default: cout << "无效选项。\n"; break;
    }
    return true;
}

void AdminMenu::showMenu() const {
    cout << "\n╔═══════════════════════════════════════════════╗\n"
         << "║                超级管理员界面                 ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║               【全局账号管理】                ║\n"
         << "║                1. 查看全部账号                ║\n"
         << "║                2. 新增单个账号                ║\n"
         << "║          3. 批量新增账号（名单文件）          ║\n"
         << "║                  4. 删除账号                  ║\n"
         << "║               5. 禁用/启用账号                ║\n"
         << "║              6. 重置某个账号密码              ║\n"
         << "║           7. 重置所有学生/教师密码            ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║              【数据维护与复核】               ║\n"
         << "║               8. 数据维护与日志               ║\n"
         << "║                9. 批量导入成绩                ║\n"
         << "║             10. 查询成绩复核申请              ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                 【报表导出】                  ║\n"
         << "║                 11. 导出报表                  ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                 【个人账号】                  ║\n"
         << "║               12. 修改登录密码                ║\n"
         << "║             13. 查看我的登录记录              ║\n"
         << "╠═══════════════════════════════════════════════╣\n"
         << "║                  0. 返回上级                  ║\n"
         << "╚═══════════════════════════════════════════════╝\n\n";
}

void AdminMenu::listAccounts() const {
    const auto& all = accounts_.all();
    cout << "\n---- 全部账号（共 " << all.size() << " 个）----\n";
    cout << "账号\t姓名\t角色\t状态\t建号时间\n";
    for (const auto& u : all) {
        cout << u.id << '\t' << u.name << '\t' << roleToChinese(u.role)
                  << '\t' << (u.active ? "正常" : "已禁用") << '\t' << u.createdAt << '\n';
    }
    data_.log.addlog(user_.id, "管理员", "查看账号列表", "成功");
}

void AdminMenu::addAccount() {
    cout << "\n---- 新增单个账号 ----\n";
    const string id = readLine("账号（学号/工号，直接回车取消）: ");
    if (id.empty()) return;
    const string name = readLine("姓名: ");
    const string roleChoice = readLine("角色 1=学生 2=教师: ");
    if (!cin) return;
    if (roleChoice != "1" && roleChoice != "2") {
        cout << "角色只能选 1 或 2，已取消。\n";
        data_.log.addlog(user_.id, "管理员", "新增账号", "失败：" + id + " 角色无效");
        return;
    }
    const Role role = (roleChoice == "2") ? Role::Teacher : Role::Student;
    string error;
    if (accounts_.create(id, name, role, error)) {
        cout << "已创建账号 " << id << "（" << roleToChinese(role)
                  << "），初始密码：" << AccountAdmin::initialPassword() << "\n";
        data_.log.addlog(user_.id, "管理员", "新增账号",
              id + " " + name + " " + roleToChinese(role));
    } else {
        cout << "创建失败：" << error << '\n';
        data_.log.addlog(user_.id, "管理员", "新增账号", "失败：" + id + " " + error);
    }
}

void AdminMenu::importAccounts() {
    cout << "\n---- 批量新增账号 ----\n";
    cout << "名单文件每行格式：id|name|role（role 可写 student/teacher 或 学生/教师）\n";
    const string def = (data_.directory / "account_batch.txt").string();
    const string path = readLine("名单文件路径 [" + def + "]: ");
    if (!cin) return;
    const BatchResult r = accounts_.importFromFile(path.empty() ? def : path);

    cout << "\n批量导入结果：新增 " << r.added << " 个，失败 " << r.failed << " 个\n";
    const size_t showLimit = 10;
    for (size_t i = 0; i < r.errors.size() && i < showLimit; ++i)
        cout << "  - " << r.errors[i] << '\n';
    if (r.errors.size() > showLimit)
        cout << "  ...（还有 " << (r.errors.size() - showLimit) << " 条错误未显示）\n";
    if (r.added > 0)
        cout << "新增账号的初始密码均为：" << AccountAdmin::initialPassword() << "\n";
    string detail = "新增 " + to_string(r.added) + " 失败 " + to_string(r.failed);
    if (!r.errors.empty()) detail += "；错误：" + r.errors.front();
    data_.log.addlog(user_.id, "管理员", "批量新增账号", detail);
}

void AdminMenu::removeAccount() {
    cout << "\n---- 删除账号 ----\n";
    const string id = readLine("要删除的账号（直接回车取消）: ");
    if (id.empty()) return;
    const string confirm = readLine("确认删除账号 " + id + "？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "已取消。\n";
        return;
    }
    string error;
    if (accounts_.remove(id, error)) {
        cout << "已删除账号 " << id << "（学生档案保留，不会随之删除）。\n";
        data_.log.addlog(user_.id, "管理员", "删除账号", id);
    } else {
        cout << "删除失败：" << error << '\n';
        data_.log.addlog(user_.id, "管理员", "删除账号", "失败：" + id + " " + error);
    }
}

void AdminMenu::toggleAccount() {
    cout << "\n---- 禁用/启用账号 ----\n";
    const string id = readLine("要操作的账号（直接回车取消）: ");
    if (id.empty()) return;
    const User* target = nullptr;
    for (const auto& x : accounts_.all())
        if (x.id == id) target = &x;
    if (!target) {
        cout << "账号不存在：" << id << '\n';
        data_.log.addlog(user_.id, "管理员", "启用或禁用账号", "失败：账号 " + id + " 不存在");
        return;
    }
    const bool makeActive = !target->active;
    const string action = makeActive ? "启用账号" : "禁用账号";
    cout << "账号 " << id << " 当前：" << (target->active ? "正常" : "已禁用")
              << "，将改为：" << (makeActive ? "正常" : "已禁用") << '\n';
    const string confirm = readLine("确认？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "已取消。\n";
        return;
    }
    string error;
    if (accounts_.setActive(id, makeActive, error)) {
        cout << "已更新。\n";
        data_.log.addlog(user_.id, "管理员", action, id);
    } else {
        cout << "操作失败：" << error << '\n';
        data_.log.addlog(user_.id, "管理员", action, "失败：" + id + " " + error);
    }
}

void AdminMenu::resetPassword() {
    cout << "\n---- 重置某个账号密码 ----\n";
    const string id = readLine("账号（直接回车取消）: ");
    if (id.empty()) return;
    const string confirm = readLine("确认把 " + id + " 的密码重置为初始密码？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "已取消。\n";
        return;
    }
    string error;
    if (accounts_.resetPassword(id, error)) {
        cout << "已重置，新密码：" << AccountAdmin::initialPassword()
                  << "（已加盐哈希存储）。\n";
        data_.log.addlog(user_.id, "管理员", "重置账号密码", id);
    } else {
        cout << "重置失败：" << error << '\n';
        data_.log.addlog(user_.id, "管理员", "重置账号密码", "失败：" + id + " " + error);
    }
}

void AdminMenu::resetAllPasswords() {
    cout << "\n---- 重置所有学生/教师密码 ----\n";
    const string confirm =
        readLine("将重置全部学生、教师账号密码为初始密码，管理员账号不受影响。确认？(y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "已取消。\n";
        return;
    }
    const int n = accounts_.resetAllPasswords();
    if (n < 0) {
        cout << "重置未保存，请检查 users.txt。\n";
        data_.log.addlog(user_.id, "管理员", "重置全部账号密码", "失败：无法保存账号文件");
        return;
    }
    cout << "已重置 " << n << " 个账号，新密码：" << AccountAdmin::initialPassword()
              << "\n";
    data_.log.addlog(user_.id, "管理员", "重置全部账号密码",
          "重置 " + to_string(n) + " 个");
}

void AdminMenu::exportReports() const {
    const string folder = (data_.directory / "exports" / "admin").string();
    ReportExporter exporter(data_.students, data_.grades, data_.courses, folder, &data_.log);
    while (true) {
        cout << "\n---- 导出报表 ----\n"
             << "  1. 导出全部五类\n"
             << "  2. 学生信息表\n"
             << "  3. 全科成绩单\n"
             << "  4. 排名表\n"
             << "  5. 统计报表\n"
             << "  6. 操作日志\n"
             << "  0. 返回\n";

        const string stamp = nowStamp();
        vector<string> paths;
        string singleReport;
        const int choice = askChoice();
        switch (choice) {
            case 1: paths = exporter.exportAll(stamp); break;
            case 2: singleReport = exporter.exportStudentInfo(stamp); break;
            case 3: singleReport = exporter.exportGradeSheet(stamp); break;
            case 4: singleReport = exporter.exportRanking(stamp); break;
            case 5: singleReport = exporter.exportStatistics(stamp); break;
            case 6: singleReport = exporter.exportLogs(stamp); break;
            case 0: return;
            default: cout << "无效选项。\n"; continue;
        }
        if (!singleReport.empty()) paths.push_back(singleReport);
        if (paths.empty()) {
            cout << "导出失败：请检查 exports 目录是否可写。\n";
            data_.log.addlog(user_.id, "管理员", "导出报表", "失败");
        } else {
            for (const auto& path : paths) cout << "已生成：" << path << '\n';
            string detail = "生成 " + to_string(paths.size()) + " 个文件，时间戳 " + stamp;
            if (choice == 1 && paths.size() < 5) {
                detail += "，失败 " + to_string(5 - paths.size()) + " 份";
            }
            data_.log.addlog(user_.id, "管理员", "导出报表", detail);
        }
    }
}

}  // namespace sms
