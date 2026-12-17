#pragma once

#include <iostream>
#include <string>
using namespace std;
namespace sms {

class OperationLog;

// 正式程序验证管理员身份后，从管理员菜单调用。
// dataDirectory 应与学生端、教师端使用同一个数据目录。
bool runAdminDataMenu(const string& dataDirectory,
                      istream& input, ostream& output,
                      const OperationLog* audit = nullptr,
                      const string& adminId = "");

}  // namespace sms
