#pragma once

namespace sms {

struct SchoolData;
struct User;

// 三个角色共用复核模块，菜单根据登录身份显示对应选项。
void runGradeReviewMenu(SchoolData& data, const User& actor);

}  // namespace sms
