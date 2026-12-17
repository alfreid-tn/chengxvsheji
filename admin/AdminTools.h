#pragma once

#include "User.h"

#include <iosfwd>
#include <string>

namespace sms {

class OperationLog;

// 登录成功后传入当前管理员账号。
void runAdminTools(const User& actor, const std::string& dataDirectory,
                   const OperationLog& audit, std::istream& input, std::ostream& output);

}  // namespace sms
