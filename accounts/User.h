#pragma once
// 账号模型：一个 User 对应 users.txt 里的一行
#include <string>

using namespace std;

namespace sms {

enum class Role { Student, Teacher, Admin, Unknown };

string roleToString(Role r);       // "student" / "teacher" / "admin"
Role roleFromString(const string& s);
string roleToChinese(Role r);      // 界面显示用

struct User {
    string id;         // 学号/工号/管理员编号，登录名
    string name;       // 姓名（冗余存一份，便于登录后直接显示）
    Role role = Role::Unknown;
    string salt;       // 十六进制随机盐
    string pwdHash;    // 带 simple-hash$ 前缀的密码哈希
    bool active = true;     // false = 被禁用，禁止登录
    string createdAt;  // 建号时间 "YYYY-MM-DD HH:MM:SS"
};

}  // namespace sms
