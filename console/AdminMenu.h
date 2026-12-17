#pragma once

#include "AccountAdmin.h"
#include "SchoolData.h"

namespace sms {

class AdminMenu {
public:
    AdminMenu(SchoolData& data, const User& admin);

    // 返回 false 表示数据维护后重新加载失败。
    bool run();

private:
    void showMenu() const;
    void listAccounts() const;
    void addAccount();
    void importAccounts();
    void removeAccount();
    void toggleAccount();
    void resetPassword();
    void resetAllPasswords();
    void exportReports() const;

    SchoolData& data_;
    const User& admin_;
    AccountAdmin accounts_;
};

}  // namespace sms
