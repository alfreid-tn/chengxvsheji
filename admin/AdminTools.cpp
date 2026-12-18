#include "AdminTools.h"
#include "AdminData.h"
#include "OperationLog.h"

#include <filesystem>
#include <iostream>

using namespace std;

namespace sms {
namespace {

    //先输出提示语，在再读取一整行到特text；
bool readLine(istream& input, ostream& output, const string& prompt, string& text) {
    output << prompt;
    return static_cast<bool>(getline(input, text));
}

void showResult(bool ok, const string& message, const string& error, ostream& output) {
    output << (ok ? message : error) << '\n';
}//选择输出成功信息还是错误信息

}  // namespace

void runAdminTools(const User& actor, const string& dataDirectory,
                   const OperationLog& audit, istream& input, ostream& output) {
    if (actor.role != Role::Admin || !actor.active || actor.id.empty()) {
        output << "只有已登录且启用的管理员可以使用此菜单。\n";
        return;
    }

    //准备数据目录
    const filesystem::path directory(dataDirectory);
    error_code fileError;
    filesystem::create_directories(directory, fileError);
    if (fileError) {
        output << "无法打开数据目录。\n";
        return;
    }

    const auto record = [&](const string& action, bool ok, const string& error) {
        if (!audit.addlog(actor.id, "管理员", action, ok ? "成功" : "失败：" + error)) {
            output << "操作日志写入失败。\n";
        }
    };


    //主菜单循环
    string choice;
    while (true) {
        output << "\n管理员工具\n"
               << "1.数据维护  2.检索日志  3.导出日志  4.清空日志\n"
               << "0.返回\n";
        if (!readLine(input, output, "请选择：", choice) || choice == "0") return;

        string error;
        if (choice == "1") {
            runAdminDataMenu(dataDirectory, input, output, &audit, actor.id);
        } else if (choice == "2" || choice == "3") {
            string account, keyword;
            if (!readLine(input, output, "账号（可留空）：", account)
                || !readLine(input, output, "关键词（可留空）：", keyword)) return;
            if (choice == "2") {
                vector<string> lines;
                const bool ok = audit.search(actor, account, keyword, lines, error);
                if (!ok) output << error << '\n';
                else if (lines.empty()) output << "暂无符合条件的日志。\n";
                else for (const string& line : lines) output << line << '\n';
                record("检索操作日志", ok, error);
            } else {
                const auto destination = directory / "audit_export.txt";
                const bool ok = audit.exportTo(actor, account, keyword,
                                               destination.string(), error);
                //导出路径固定为数据目录下的 `audit_export.txt`，每次导出都会覆盖上一次的同名文件（`OperationLog::exportTo`
                //内部会拒绝目标和源日志 `logs.txt` 指向同一个文件，比如通过符号链接或路径写法绕过）。
                showResult(ok, "日志已导出到 " + destination.string(), error, output);
                record("导出操作日志", ok, error);
            }
        } else if (choice == "4") {
            string confirmation;
            if (!readLine(input, output, "输入 YES 确认清空日志：", confirmation)) return;
            if (confirmation != "YES") continue;
            const bool ok = audit.clear(actor, error);
            showResult(ok, "已清空旧日志，并记录本次操作。", error, output);
            if (!ok) record("清空操作日志", ok, error);
        } else {
            output << "请输入菜单中的选项。\n";
        }
    }
}

}  // namespace sms
