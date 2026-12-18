#pragma once

#include "AccountAdmin.h"
#include "Menu.h"

namespace sms {

class AdminMenu : public Menu {
public:
    AdminMenu(SchoolData& data, const User& admin);

private:
    void showMenu() const override;//重写父类虚函数
    bool handleChoice(int choice) override;
    void listAccounts() const;
    void addAccount();
    void importAccounts();
    void removeAccount();
    void toggleAccount();
    void resetPassword();
    void resetAllPasswords();
    void exportReports() const;

    AccountAdmin accounts_;
};

}  // namespace sms
