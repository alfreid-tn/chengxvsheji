#pragma once

#include "UserRepository.h"

namespace sms {

struct BatchResult {
    int added = 0;
    int failed = 0;
    std::vector<std::string> errors;
};

class AccountAdmin {
public:
    explicit AccountAdmin(UserRepository& users);
    static const std::string& initialPassword();
    const std::vector<User>& all() const { return users_.all(); }
    bool create(const std::string& id, const std::string& name, Role role, std::string& error);
    BatchResult importFromFile(const std::string& path);
    bool remove(const std::string& id, std::string& error);
    bool setActive(const std::string& id, bool active, std::string& error);
    bool resetPassword(const std::string& id, std::string& error);
    int resetAllPasswords();

private:
    UserRepository& users_;
};

}  // namespace sms
