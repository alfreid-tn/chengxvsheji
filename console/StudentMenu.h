#pragma once

#include "SchoolData.h"

namespace sms {

class StudentMenu {
public:
    StudentMenu(SchoolData& data, const User& student);
    void run();

private:
    void showMenu() const;
    const Student* findProfile() const;

    void showProfile() const;
    void showGrades() const;
    void showRank() const;
    void exportGrades() const; //处理菜单输入，拿到谁要导出、导出哪一科、保存到哪儿。

    SchoolData& data_;
    const User& student_;
};

}  // namespace sms
