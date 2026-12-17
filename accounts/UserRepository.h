#pragma once
// users.txt 的读写与增删改。所有改动手动 save() 落盘。
#include "User.h"

#include <string>
#include <vector>

namespace sms {

class UserRepository {
public:
    explicit UserRepository(std::string path);

    bool load();          // 文件不存在视为空表，返回 true
    bool save() const;

    const std::vector<User>& all() const { return users_; }

    User* find(const std::string& id);              // 找不到返回 nullptr
    const User* find(const std::string& id) const;
    bool exists(const std::string& id) const { return find(id) != nullptr; }

    // 新增账号前请自行调用 makeSalt()/hash() 填好 salt 与 pwdHash
    bool add(const User& user);
    bool remove(const std::string& id);
    bool setActive(const std::string& id, bool active);

    // 重置/修改密码：内部重新造盐并改哈希，明文不落盘
    bool setPassword(const std::string& id, const std::string& newPassword);

    const std::string& path() const { return path_; }

private:
    std::string path_;
    std::vector<User> users_;
};

}  // namespace sms
