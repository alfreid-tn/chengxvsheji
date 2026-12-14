#pragma once
// 认证服务：学生需求 1、教师需求 1 的核心
// —— 登录（含越权与禁用拦截）、自助改密、查看个人登录记录。
#include "User.h"

#include <string>
#include <vector>

namespace sms {

class UserRepository;

struct LoginResult {
    bool ok = false;
    std::string message;  // 失败原因，直接给界面显示
    User user;            // 成功时的账号副本
};

struct LoginRecord {
    std::string time;
    std::string id;
    std::string role;
    bool success = false;
};

class AuthService {
public:
    AuthService(UserRepository& users, std::string recordPath);

    // 从入口进来的角色必须与账号角色一致，否则视为越权
    LoginResult login(const std::string& id,
                      const std::string& password,
                      Role expectedRole);

    // 改密：校验旧密码 -> 校验新密码规则 -> 重新加盐哈希 -> 落盘
    bool changePassword(const std::string& id,
                        const std::string& oldPassword,
                        const std::string& newPassword,
                        std::string& error);

    // 只返回本人的记录，最新在前
    std::vector<LoginRecord> loginHistory(const std::string& id) const;

    static bool isValidNewPassword(const std::string& pwd, std::string& error);

private:
    void appendRecord(const LoginRecord& rec);

    UserRepository& users_;
    std::string recordPath_;
};

}  // namespace sms
