#include "AccountAdmin.h"

#include "Common.h"
#include "PasswordHasher.h"

#include <fstream>
#include <sstream>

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

    if (!users_.add(u)) {
        error = "新增账号失败。";
        return false;
    }
    if (!users_.save()) {
        error = "保存失败，请检查 data/users.txt 是否可写。";
        return false;
    }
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
    users_.remove(id);
    if (!users_.save()) {
        error = "保存失败，请检查 data/users.txt 是否可写。";
        return false;
    }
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
    users_.setActive(id, active);
    if (!users_.save()) {
        error = "保存失败，请检查 data/users.txt 是否可写。";
        return false;
    }
    return true;
}

bool AccountAdmin::resetPassword(const std::string& id, std::string& error) {
    const User* u = users_.find(id);
    if (!u) {
        error = "账号不存在：" + id;
        return false;
    }
    users_.setPassword(id, initialPassword());
    if (!users_.save()) {
        error = "保存失败，请检查 data/users.txt 是否可写。";
        return false;
    }
    return true;
}

int AccountAdmin::resetAllPasswords() {
    int count = 0;
    // 先把 id 拷出来，再逐个改，避免遍历时改动容器
    std::vector<std::string> targets;
    for (const auto& u : users_.all())
        if (u.role != Role::Admin) targets.push_back(u.id);

    for (const auto& id : targets) {
        users_.setPassword(id, initialPassword());
        ++count;
    }
    users_.save();
    return count;
}

}  // namespace sms
