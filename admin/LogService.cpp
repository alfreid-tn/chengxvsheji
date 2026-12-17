#include "LogService.h"

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

namespace sms {
namespace {

string roleLabel(Role role) {
    switch (role) {
        case Role::Student: return "学生";
        case Role::Teacher: return "教师";
        case Role::Admin: return "管理员";
        default: return "未知身份";
    }
}

string cleanField(string value) {
    for (char& ch : value) {
        if (ch == '|' || ch == '\r' || ch == '\n') ch = ' ';
    }
    return value;
}

string makeLine(const string& id, Role role, const string& action, const string& result) {
    const time_t now = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    ostringstream line;
    line << put_time(&local, "%Y-%m-%d %H:%M:%S") << '|'
         << cleanField(id) << '|' << roleLabel(role) << '|'
         << cleanField(action) << '|' << cleanField(result);
    return line.str();
}

bool readLines(const string& path, vector<string>& lines) {
    error_code error;
    const bool exists = filesystem::exists(path, error);
    if (error) return false;
    if (!exists) return true;
    ifstream file(path);
    if (!file) return false;
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    return file.eof() && !file.bad();
}

string lineAccount(const string& line) {
    const auto first = line.find('|');
    if (first == string::npos) return "";
    const auto last = line.find('|', first + 1);
    if (last == string::npos) return "";
    return line.substr(first + 1, last - first - 1);
}

bool replaceLines(const string& destination, const vector<string>& lines) {
    const string temporary = destination + ".tmp";
    ofstream file(temporary);
    if (!file) return false;
    for (const string& line : lines) file << line << '\n';
    file.close();
    error_code error;
    if (file) {
        filesystem::rename(temporary, destination, error);
        if (!error) return true;
    }
    filesystem::remove(temporary, error);
    return false;
}

}  // namespace

LogService::LogService(const string& filePath) : filePath_(filePath) {}

bool LogService::log(const string& userId, Role role, const string& action,
                     const string& result) const {
    ofstream file(filePath_, ios::app);
    if (!file) return false;
    file << makeLine(userId, role, action, result) << '\n';
    file.close();
    return static_cast<bool>(file);
}

vector<string> LogService::allLines() const {
    vector<string> lines;
    if (!readLines(filePath_, lines)) lines.clear();
    return lines;
}

bool LogService::search(Role role, const string& userId, const string& keyword,
                        vector<string>& matches, string& error) const {
    error.clear();
    if (role != Role::Admin) {
        error = "只有管理员可以检索操作日志。";
        return false;
    }

    vector<string> lines;
    if (!readLines(filePath_, lines)) {
        error = "无法读取操作日志。";
        return false;
    }

    matches.clear();
    for (const string& line : lines) {
        if (!userId.empty() && lineAccount(line) != userId) continue;
        if (!keyword.empty() && line.find(keyword) == string::npos) continue;
        matches.push_back(line);
    }
    return true;
}

bool LogService::exportTo(Role role, const string& userId, const string& keyword,
                          const string& destination, string& error) const {
    vector<string> lines;
    if (!search(role, userId, keyword, lines, error)) return false;

    error_code pathError;
    if (destination.empty() || filesystem::equivalent(filePath_, destination, pathError)
        || filesystem::path(filePath_).lexically_normal()
           == filesystem::path(destination).lexically_normal()) {
        error = "请指定独立的日志导出文件。";
        return false;
    }
    if (!replaceLines(destination, lines)) {
        error = "无法保存日志导出文件。";
        return false;
    }
    return true;
}

bool LogService::clear(Role role, const string& adminId, string& error) const {
    error.clear();
    if (role != Role::Admin || adminId.empty()) {
        error = "只有已登录的管理员可以清空日志。";
        return false;
    }
    if (!replaceLines(filePath_, {makeLine(adminId, role, "清空操作日志", "成功")})) {
        error = "清空失败，原操作日志保留。";
        return false;
    }
    return true;
}

}  // namespace sms
