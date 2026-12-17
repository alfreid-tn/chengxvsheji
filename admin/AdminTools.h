#pragma once

#include "User.h"

#include <iosfwd>
#include <string>

namespace sms {

// 登录成功后传入当前账号。返回 true 表示恢复成功，调用方须重载仓储并重新登录。
bool runAdminTools(const User& actor, const std::string& dataDirectory,
                   std::istream& input, std::ostream& output);

}  // namespace sms
