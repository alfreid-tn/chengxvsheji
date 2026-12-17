#pragma once

#include "User.h"

#include <string>
#include <vector>
using namespace std;

namespace sms {

class LogService {
public:
    explicit LogService(const string& filePath);
    bool log(const string& userId, Role role, const string& action,
             const string& result = "成功") const;
    // 已通过管理员登录的旧菜单可以继续调用这个查看接口。
    vector<string> allLines() const;
    bool search(Role role, const string& userId, const string& keyword,
                vector<string>& matches, string& error) const;
    bool exportTo(Role role, const string& userId, const string& keyword,
                  const string& destination, string& error) const;
    bool clear(Role role, const string& adminId, string& error) const;

private:
    string filePath_;
};

}  // namespace sms
