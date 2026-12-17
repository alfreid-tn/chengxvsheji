#pragma once

#include "User.h"

#include <string>
#include <vector>

using namespace std;

namespace sms {

// logs.txt 每行一条：时间|账号|角色|操作|详情
struct LogEntry {
    string time;
    string userId;
    string role;
    string action;
    string detail;
};

class OperationLog {
public:
    explicit OperationLog(const string& path);

    bool addlog(const string& userId, const string& role,
                const string& action, const string& detail = "成功") const;
    vector<LogEntry> all() const;

    bool search(const User& actor, const string& userId, const string& keyword,
                vector<string>& matches, string& error) const;
    bool exportTo(const User& actor, const string& userId, const string& keyword,
                  const string& destination, string& error) const;
    bool clear(const User& actor, string& error) const;

private:
    string path_;
};

}  // namespace sms
