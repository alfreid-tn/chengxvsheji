#pragma once

#include "User.h"

#include <string>
#include <vector>

namespace sms {

class LogService {
public:
    explicit LogService(const std::string& filePath);
    bool log(const std::string& userId, Role role, const std::string& action,
             const std::string& result = "成功") const;
    // 已通过管理员登录的旧菜单可以继续调用这个查看接口。
    std::vector<std::string> allLines() const;
    bool search(Role role, const std::string& userId, const std::string& keyword,
                std::vector<std::string>& matches, std::string& error) const;
    bool exportTo(Role role, const std::string& userId, const std::string& keyword,
                  const std::string& destination, std::string& error) const;
    bool clear(Role role, const std::string& adminId, std::string& error) const;

private:
    std::string filePath_;
};

}  // namespace sms
