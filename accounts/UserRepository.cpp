#include "UserRepository.h"
#include "Common.h"
#include "PasswordHasher.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

using namespace std;

namespace sms {
namespace {

bool safeField(const string& s) {
    return !s.empty() && s.find_first_of("|\r\n") == string::npos;
}

}  // namespace

string roleToString(Role role) {
    switch (role) {
        case Role::Student: return "student";
        case Role::Teacher: return "teacher";
        case Role::Admin: return "admin";
        default: return "unknown";
    }
}

Role roleFromString(const string& role) {
    if (role == "student" || role == "学生") return Role::Student;
    if (role == "teacher" || role == "教师") return Role::Teacher;
    if (role == "admin" || role == "管理员") return Role::Admin;
    return Role::Unknown;
}

string roleToChinese(Role role) {
    switch (role) {
        case Role::Student: return "学生";
        case Role::Teacher: return "教师";
        case Role::Admin: return "管理员";
        default: return "未知";
    }
}

UserRepository::UserRepository(string path) : path_(std::move(path)) {}

bool UserRepository::load() {
    ifstream file(path_);
    if (!file) {
        error_code error;
        if (filesystem::exists(path_, error) || error) return false;
        users_.clear();
        return true;
    }

    vector<User> loaded;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto fields = splitFields(line);
        if (fields.size() != 7 || !safeField(fields[0]) || !safeField(fields[1])
            || fields[3].empty() || fields[4].empty()) return false;
        const Role role = roleFromString(fields[2]);
        if (role == Role::Unknown) return false;
        const string& flag = fields[5];
        if (flag != "1" && flag != "0" && flag != "true" && flag != "false") return false;
        if (any_of(loaded.begin(), loaded.end(), [&](const User& user) {
                return user.id == fields[0];
            })) return false;

        loaded.push_back({fields[0], fields[1], role, fields[3], fields[4],
                          flag == "1" || flag == "true", fields[6]});
    }
    if (file.bad()) return false;
    users_.swap(loaded);
    return true;
}

bool UserRepository::save() const {
    ostringstream output;
    output << "# id|name|role|salt|pwdHash|active|createdAt\n";
    for (const User& user : users_) {
        output << user.id << '|' << user.name << '|' << roleToString(user.role) << '|'
               << user.salt << '|' << user.pwdHash << '|' << user.active << '|'
               << user.createdAt << '\n';
    }
    return writeTextFile(path_, output.str());
}

User* UserRepository::find(const string& id) {
    for (User& user : users_) if (user.id == id) return &user;
    return nullptr;
}

const User* UserRepository::find(const string& id) const {
    for (const User& user : users_) if (user.id == id) return &user;
    return nullptr;
}

bool UserRepository::add(const User& user) {
    if (!safeField(user.id) || !safeField(user.name) || !safeField(user.salt)
        || !safeField(user.pwdHash) || !safeField(user.createdAt)
        || user.role == Role::Unknown || exists(user.id)) return false;
    users_.push_back(user);
    return true;
}

bool UserRepository::remove(const string& id) {
    const auto found = find_if(users_.begin(), users_.end(),
                               [&](const User& user) { return user.id == id; });
    if (found == users_.end()) return false;
    users_.erase(found);
    return true;
}

bool UserRepository::setActive(const string& id, bool active) {
    User* user = find(id);
    if (!user) return false;
    user->active = active;
    return true;
}

bool UserRepository::setPassword(const string& id, const string& newPassword) {
    User* user = find(id);
    if (!user || newPassword.empty()) return false;
    try {
        string salt = PasswordHasher::makeSalt();
        string hash = PasswordHasher::hash(newPassword, salt);
        user->salt.swap(salt);
        user->pwdHash.swap(hash);
        return true;
    } catch (const exception&) {
        return false;
    }
}

}  // namespace sms
