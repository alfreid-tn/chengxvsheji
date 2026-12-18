#pragma once

#include "SchoolData.h"
namespace sms {

// 登录发生在创建具体菜单对象之前。
bool login(SchoolData& data, Role role, User& user);

class Menu {
public:
    Menu(SchoolData& data, const User& user);
    virtual ~Menu() = default;

    // 三个角色共用的菜单运行流程。
    bool run();

protected:
    SchoolData& data_;
    const User& user_;

    // 三个角色都可以使用的功能。
    void changePassword();
    void showLoginHistory();

    void openGradeReview();

    // 共用选课、成绩显示和成绩导入。
    const CourseDetails* selectCourse(const string& action) const;
    void printStudentGrades(const Student& student) const;
    void importGrades(const vector<string>& classIds = {});

    // 各角色重写自己的菜单显示和选项处理。
    virtual void showMenu() const = 0;
    // 正常处理后返回 true，遇到无法继续的错误时返回 false。
    virtual bool handleChoice(int choice) = 0;
};

}  // namespace sms
