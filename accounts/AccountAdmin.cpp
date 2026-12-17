#include "AccountAdmin.h"

#include "Common.h"
#include "PasswordHasher.h"

#include <fstream>
#include <utility>

namespace sms {

const std::string& AccountAdmin::initialPassword() {
    static const std::string pwd = "123456";
    return pwd;
}

AccountAdmin::AccountAdmin(UserRepository& users) : users_(users) {}

bool AccountAdmin::create(const std::string& id, const std::string& name,
                          Role role, std::string& error) {
    if (id.empty()) {
        error = "账号不能为空。";
        return false;
    }
    if (name.empty()) {
        error = "姓名不能为空。";
        return false;
    }
    if (id.find('|') != std::string::npos || name.find('|') != std::string::npos) {
        error = "账号和姓名不能包含竖线字符 |。";
        return false;
    }
    if (role != Role::Student && role != Role::Teacher) {
        error = "只能新增学生或教师账号。";
        return false;
    }
    if (users_.exists(id)) {
        error = "账号已存在：" + id;
        return false;
    }

    User u;
    u.id = id;
    u.name = name;
    u.role = role;
    u.active = true;
    u.createdAt = nowTimestamp();
    u.salt = PasswordHasher::makeSalt();
    u.pwdHash = PasswordHasher::hash(initialPassword(), u.salt);

    auto pending = users_;
    if (!pending.add(u)) {
        error = "新增账号失败。";
        return false;
    }
    if (!pending.save()) {
        error = "保存失败，请检查 users.txt 是否可写。";
        return false;
    }
    users_ = std::move(pending);
    return true;
}

BatchResult AccountAdmin::importFromFile(const std::string& path) {
    BatchResult result;
    std::ifstream in(path);
    if (!in) {
        result.errors.push_back("无法打开名单文件：" + path);
        return result;
    }

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        // 切字段
        std::vector<std::string> f;
        std::string cur;
        for (const char ch : line) {
            if (ch == '|') { f.push_back(trim(cur)); cur.clear(); }
            else cur.push_back(ch);
        }
        f.push_back(trim(cur));

        if (f.size() < 3) {
            ++result.failed;
            result.errors.push_back("第 " + std::to_string(lineNo) +
                                    " 行：字段不足，格式应为 id|name|role");
            continue;
        }

        Role role = roleFromString(f[2]);
        if (role == Role::Unknown) {
            if (f[2] == "学生") role = Role::Student;
            else if (f[2] == "教师") role = Role::Teacher;
        }
        if (role == Role::Unknown || role == Role::Admin) {
            ++result.failed;
            result.errors.push_back("第 " + std::to_string(lineNo) +
                                    " 行：角色不合法，只能写 student 或 teacher");
            continue;
        }

        std::string error;
        if (create(f[0], f[1], role, error)) {
            ++result.added;
        } else {
            ++result.failed;
            result.errors.push_back("第 " + std::to_string(lineNo) + " 行（" +
                                    f[0] + "）：" + error);
        }
    }
    if (!in.eof()) result.errors.push_back("读取名单文件失败：" + path);
    return result;
}

bool AccountAdmin::remove(const std::string& id, std::string& error) {
    const User* u = users_.find(id);
    if (!u) {
        error = "账号不存在：" + id;
        return false;
    }
    if (u->role == Role::Admin) {
        error = "不能删除超级管理员账号。";
        return false;
    }
    auto pending = users_;
    if (!pending.remove(id) || !pending.save()) {
        error = "保存失败，请检查 users.txt 是否可写。";
        return false;
    }
    users_ = std::move(pending);
    return true;
}

bool AccountAdmin::setActive(const std::string& id, bool active, std::string& error) {
    const User* u = users_.find(id);
    if (!u) {
        error = "账号不存在：" + id;
        return false;
    }
    if (u->role == Role::Admin && !active) {
        error = "不能禁用超级管理员账号。";
        return false;
    }
    auto pending = users_;
    if (!pending.setActive(id, active) || !pending.save()) {
        error = "保存失败，请检查 users.txt 是否可写。";
        return false;
    }
    users_ = std::move(pending);
    return true;
}

bool AccountAdmin::resetPassword(const std::string& id, std::string& error) {
    const User* u = users_.find(id);
    if (!u) {
        error = "账号不存在：" + id;
        return false;
    }
    auto pending = users_;
    if (!pending.setPassword(id, initialPassword()) || !pending.save()) {
        error = "保存失败，请检查 users.txt 是否可写。";
        return false;
    }
    users_ = std::move(pending);
    return true;
}

int AccountAdmin::resetAllPasswords() {
    auto pending = users_;
    int count = 0;
    for (const auto& user : users_.all()) {
        if (user.role == Role::Admin) continue;
        if (!pending.setPassword(user.id, initialPassword())) return -1;
        ++count;
    }
    if (count > 0 && !pending.save()) return -1;
    users_ = std::move(pending);
    return count;
}

}  // namespace sms
