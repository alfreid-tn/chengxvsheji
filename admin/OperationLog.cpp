#include "OperationLog.h"
#include "Common.h"

#include <filesystem>
#include <fstream>

using namespace std;

namespace sms {
namespace {

string cleanField(string field) {
    for (char& ch : field) {
        if (ch == '|' || ch == '\n' || ch == '\r') ch = ' ';
    }
    return trim(field);// 清除字段中的非法字符。
}

// 普通写入和清空后的留痕都用同一种格式。时间|账号|角色|操作|详情
string makeLine(const string& userId, const string& role,
                const string& action, const string& detail) {
    return nowTimestamp() + "|" + cleanField(userId) + "|" + cleanField(role)
           + "|" + cleanField(action) + "|" + cleanField(detail) + "\n";
}

bool readLines(const string& path, vector<string>& lines) {
    ifstream file(path);
    if (!file) {
        // 第一次使用时日志可能还不存在。读取失败和空日志要区分。
        error_code error;
        const bool exists = filesystem::exists(path, error);
        return !exists && !error;
    }
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    return file.eof() && !file.bad();//正常读到文件尾才结束循环
}

// 管理员身份判定
bool isActiveAdmin(const User& actor) {
    return actor.role == Role::Admin && actor.active && !actor.id.empty();
}

}  // namespace

OperationLog::OperationLog(const string& path) : path_(path) {}

// 一、追加一条日志。这里会自动填上当前时间。
bool OperationLog::addlog(const string& userId, const string& role,
                          const string& action, const string& detail) const {
    ofstream file(path_, ios::app);
    if (!file) return false;//打开失败
    file << makeLine(userId, role, action, detail); //写入
    file.close();
    return true;
}

// 管理员的报表使用结构体里的五列来排版。
vector<LogEntry> OperationLog::all() const {
    vector<LogEntry> entries;
    vector<string> lines;
    if (!readLines(path_, lines)) return entries;

    for (const string& line : lines) {
        if (line[0] == '#') continue;
        const vector<string> fields = splitFields(line);
        if (fields.size() < 5) continue;
        entries.push_back({fields[0], fields[1], fields[2], fields[3], fields[4]});
    }
    return entries;
}

// 二、先验身份，再一行一行筛选。留空的条件表示不限。
bool OperationLog::search(const User& actor, const string& userId,
                          const string& keyword, vector<string>& matches,
                          string& error) const {
    matches.clear();
    error.clear();
    if (!isActiveAdmin(actor)) {
        error = "只有已登录且启用的管理员可以检索操作日志。";
        return false;
    }

    vector<string> lines;
    if (!readLines(path_, lines)) {
        error = "无法读取操作日志。";
        return false;
    }
    for (const string& line : lines) {
        if (!userId.empty()) {
            const vector<string> fields = splitFields(line);
            if (fields.size() < 2 || fields[1] != userId) continue;
        }
        if (!keyword.empty() && line.find(keyword) == string::npos) continue;
        matches.push_back(line);
    }
    return true;
}

// 三、导出复用检索结果，写到另一个文件。
bool OperationLog::exportTo(const User& actor, const string& userId,
                            const string& keyword, const string& destination,
                            string& error) const {
    vector<string> matches;
    if (!search(actor, userId, keyword, matches, error)) return false;

    // 拒绝同一路径、符号链接等指向原日志的路径。
    error_code pathError;
    if (destination.empty()
        || filesystem::equivalent(path_, destination, pathError)
        || filesystem::path(path_).lexically_normal()
           == filesystem::path(destination).lexically_normal()) {
        error = "请指定独立的日志导出文件。";
        return false;
    }
    string text;
    for (const string& line : matches) text += line + '\n';
    if (!writeTextFile(destination, text)) {
        error = "无法保存日志导出文件。";
        return false;
    }
    return true;
}

// 四、整份替换。新文件已经含有清空记录，写失败时保留原日志。
bool OperationLog::clear(const User& actor, string& error) const {
    error.clear();
    if (!isActiveAdmin(actor)) {
        error = "只有已登录的管理员可以清空日志。";
        return false;
    }
    const string entry = makeLine(actor.id, "管理员", "清空操作日志", "成功");
    if (!writeTextFile(path_, entry)) {
        error = "清空失败，原操作日志保留。";
        return false;
    }
    return true;
}

}  // namespace sms
