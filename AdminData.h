#pragma once

#include <iosfwd>
#include <string>

namespace sms {

class LogService;

// 正式程序验证管理员身份后，从管理员菜单调用。
// dataDirectory 应与学生端、教师端使用同一个数据目录。
bool runAdminDataMenu(const std::string& dataDirectory,
                      std::istream& input, std::ostream& output,
                      const LogService* audit = nullptr,
                      const std::string& adminId = "");

}  // namespace sms
