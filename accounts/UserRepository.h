#pragma once
// users.txt 的读写与增删改。所有改动手动 save() 落盘。
#include "User.h"

#include <string>
#include <vector>

using namespace std;
namespace sms {

class UserRepository {
public:
    explicit UserRepository(string path);

    bool load();          // 文件不存在视为空表，返回 true
    bool save() const;

    const vector<User>& all() const { return users_; }

    User* find(const string& id);              // 找不到返回 nullptr
    const User* find(const string& id) const;
    bool exists(const string& id) const { return find(id) != nullptr; }

    // 新增账号前请自行调用 makeSalt()/hash() 填好 salt 与 pwdHash
    bool add(const User& user);
    bool remove(const string& id);
    bool setActive(const string& id, bool active);

    // 重置/修改密码：内部重新造盐并改哈希，明文不落盘
    bool setPassword(const string& id, const string& newPassword);

    const string& path() const { return path_; }

private:
    string path_;
    vector<User> users_;
};

}  // namespace sms
