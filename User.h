#pragma once
// 账号模型：一个 User 对应 users.txt 里的一行
#include <string>

namespace sms {

enum class Role { Student, Teacher, Admin, Unknown };

std::string roleToString(Role r);       // "student" / "teacher" / "admin"
Role roleFromString(const std::string& s);
std::string roleToChinese(Role r);      // 界面显示用

struct User {
    std::string id;         // 学号/工号/管理员编号，登录名
    std::string name;       // 姓名（冗余存一份，便于登录后直接显示）
    Role role = Role::Unknown;
    std::string salt;       // 十六进制随机盐
    std::string pwdHash;    // SHA-256(salt + 明文) 的十六进制
    bool active = true;     // false = 被禁用，禁止登录
    std::string createdAt;  // 建号时间 "YYYY-MM-DD HH:MM:SS"
};

}  // namespace sms
