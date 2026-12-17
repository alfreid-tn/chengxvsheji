#include "OperationLog.h"

#include "Common.h"

#include <fstream>

namespace sms {
namespace {

std::string sanitize(std::string s) {
    for (char& ch : s) {
        if (ch == '|' || ch == '\n' || ch == '\r') ch = ' ';
    }
    return trim(s);
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (const char ch : line) {
        if (ch == '|') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

}  // namespace

OperationLog::OperationLog(std::string path) : path_(std::move(path)) {}

void OperationLog::append(const std::string& userId, const std::string& role,
                          const std::string& action, const std::string& detail) const {
    std::ofstream out(path_, std::ios::app);
    if (!out) return;
    out << nowTimestamp() << '|' << sanitize(userId) << '|' << sanitize(role) << '|'
        << sanitize(action) << '|' << sanitize(detail) << '\n';
}

std::vector<LogEntry> OperationLog::all() const {
    std::vector<LogEntry> out;
    std::ifstream in(path_);
    if (!in) return out;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto f = splitFields(line);
        if (f.size() < 5) continue;
        LogEntry e;
        e.time = f[0];
        e.userId = f[1];
        e.role = f[2];
        e.action = f[3];
        e.detail = f[4];
        out.push_back(std::move(e));
    }
    return out;
}

}  // namespace sms
