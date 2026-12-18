#pragma once

#include "Menu.h"

namespace sms {

class StudentMenu : public Menu {
public:
    StudentMenu(SchoolData& data, const User& student);

private:
    void showMenu() const override;
    bool handleChoice(int choice) override;
    const Student* findProfile() const;

    void showProfile() const;
    void showGrades() const;
    void showRank() const;
    void exportGrades() const; //处理菜单输入，拿到谁要导出、导出哪一科、保存到哪儿。
};

}  // namespace sms
