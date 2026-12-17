#pragma once

#include <iostream>
#include <string>
using namespace std;
namespace sms {

class LogService;
struct Student;
struct User;

// 图形界面调用，沿用管理员菜单的字段校验和文件写入。
bool addStudentRecord(const string& dataDirectory, const User& actor,
                      const Student& student, string& error);

// 正式程序验证管理员身份后，从管理员菜单调用。
// dataDirectory 应与学生端、教师端使用同一个数据目录。
bool runAdminDataMenu(const string& dataDirectory,
                      istream& input, ostream& output,
                      const LogService* audit = nullptr,
                      const string& adminId = "");

}  // namespace sms
