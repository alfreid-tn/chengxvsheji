#include "AdminTools.h"
#include "AdminData.h"
#include "BackupService.h"
#include "LogService.h"

#include <filesystem>
#include <iostream>

using namespace std;

namespace sms {
namespace {

bool readLine(istream& input, ostream& output, const string& prompt, string& text) {
    output << prompt;
    return static_cast<bool>(getline(input, text));
}

void showResult(bool ok, const string& message, const string& error, ostream& output) {
    output << (ok ? message : error) << '\n';
}

}  // namespace

bool runAdminTools(const User& actor, const string& dataDirectory,
                   istream& input, ostream& output) {
    if (actor.role != Role::Admin || !actor.active || actor.id.empty()) {
        output << "只有已登录且启用的管理员可以使用此菜单。\n";
        return false;
    }

    const filesystem::path directory(dataDirectory);
    error_code fileError;
    filesystem::create_directories(directory, fileError);
    if (fileError) {
        output << "无法打开数据目录。\n";
        return false;
    }

    const LogService audit((directory / "logs.txt").string());
    const auto record = [&](const string& action, bool ok, const string& error) {
        if (!audit.log(actor.id, actor.role, action, ok ? "成功" : "失败：" + error)) {
            output << "操作日志写入失败。\n";
        }
    };

    string choice;
    while (true) {
        output << "\n管理员工具\n"
               << "1.数据维护  2.检索日志  3.导出日志  4.清空日志\n"
               << "5.备份数据  6.恢复备份  0.返回\n";
        if (!readLine(input, output, "请选择：", choice) || choice == "0") return false;

        string error;
        if (choice == "1") {
            runAdminDataMenu(dataDirectory, input, output, &audit, actor.id);
        } else if (choice == "2" || choice == "3") {
            string account, keyword;
            if (!readLine(input, output, "账号（可留空）：", account)
                || !readLine(input, output, "关键词（可留空）：", keyword)) return false;
            if (choice == "2") {
                vector<string> lines;
                const bool ok = audit.search(actor.role, account, keyword, lines, error);
                if (!ok) output << error << '\n';
                else if (lines.empty()) output << "暂无符合条件的日志。\n";
                else for (const string& line : lines) output << line << '\n';
                record("检索操作日志", ok, error);
            } else {
                const auto destination = directory / "audit_export.txt";
                const bool ok = audit.exportTo(actor.role, account, keyword,
                                               destination.string(), error);
                showResult(ok, "日志已导出到 " + destination.string(), error, output);
                record("导出操作日志", ok, error);
            }
        } else if (choice == "4") {
            string confirmation;
            if (!readLine(input, output, "输入 YES 确认清空日志：", confirmation)) return false;
            if (confirmation != "YES") continue;
            const bool ok = audit.clear(actor.role, actor.id, error);
            showResult(ok, "已清空旧日志，并记录本次操作。", error, output);
        } else if (choice == "5" || choice == "6") {
            string name;
            if (!readLine(input, output, "备份名称：", name)) return false;
            if (choice == "5") {
                const bool ok = createDataBackup(dataDirectory, name, error);
                showResult(ok, "已备份到 backups/" + name, error, output);
                record("创建备份 " + name, ok, error);
            } else {
                string confirmation;
                if (!readLine(input, output, "输入 YES 确认恢复备份：", confirmation)) return false;
                if (confirmation != "YES") continue;
                const bool ok = restoreDataBackup(dataDirectory, name, error);
                showResult(ok, "恢复成功，请重新登录后读取恢复的数据。", error, output);
                record("恢复备份 " + name, ok, error);
                if (ok) return true;
            }
        } else {
            output << "请输入菜单中的选项。\n";
        }
    }
}

}  // namespace sms
