#include "AuthService.h"
#include "Common.h"
#include "PasswordHasher.h"
#include "UserRepository.h"

#include <algorithm>
#include <fstream>
#include <utility>

using namespace std;

namespace sms {

AuthService::AuthService(UserRepository& users, string recordPath)
    : users_(users), recordPath_(std::move(recordPath)) {}

LoginResult AuthService::login(const string& id, const string& password, Role expectedRole) {
    LoginResult result;
    const User* user = users_.find(id);
    if (!user || expectedRole == Role::Unknown || user->role != expectedRole) {
        result.message = "账号、角色或密码不正确。";
    } else if (!user->active) {
        result.message = "该账号已禁用。";
    } else if (!PasswordHasher::verify(password, user->salt, user->pwdHash)) {
        result.message = "账号、角色或密码不正确。";
    } else {
        result.ok = true;
        result.user = *user;
    }
    addlogRecord({nowTimestamp(), id, roleToString(expectedRole), result.ok});
    return result;
}

bool AuthService::changePassword(const string& id, const string& oldPassword,
                                 const string& newPassword, string& error) {
    const User* current = users_.find(id);
    if (!current || !current->active
        || !PasswordHasher::verify(oldPassword, current->salt, current->pwdHash)) {
        error = "旧密码不正确或账号不可用。";
        return false;
    }
    if (!isValidNewPassword(newPassword, error)) return false;
    auto changed = users_;
    if (!changed.setPassword(id, newPassword) || !changed.save()) {
        error = "密码保存失败，原密码仍可使用。";
        return false;
    }
    users_ = std::move(changed);
    return true;
}

bool AuthService::isValidNewPassword(const string& pwd, string& error) {
    bool letter = false, digit = false;
    for (char ch : pwd) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) letter = true;
        if (ch >= '0' && ch <= '9') digit = true;
    }
    if (pwd.size() < 6 || pwd.size() > 64 || !letter || !digit) {
        error = "密码须为 6～64 字节，并包含字母和数字。";
        return false;
    }
    error.clear();
    return true;
}

void AuthService::addlogRecord(const LoginRecord& record) {
    if (record.id.empty() || record.id.find_first_of("|\r\n") != string::npos) return;
    ofstream file(recordPath_, ios::app);
    if (file) {
        file << record.time << '|' << record.id << '|' << record.role
             << '|' << (record.success ? "1" : "0") << '\n';
    }
}

vector<LoginRecord> AuthService::loginHistory(const string& id) const {
    vector<LoginRecord> records;
    ifstream file(recordPath_);
    string line;
    while (getline(file, line)) {
        const auto fields = splitFields(trim(line));
        if (fields.size() == 4 && fields[1] == id) {
            records.push_back({fields[0], fields[1], fields[2],
                               fields[3] == "1" || fields[3] == "成功" || fields[3] == "true"});
        }
    }
    reverse(records.begin(), records.end());
    return records;
}

}  // namespace sms
