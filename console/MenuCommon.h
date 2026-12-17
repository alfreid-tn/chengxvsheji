#pragma once

#include "SchoolData.h"

namespace sms {

int askChoice(int maxChoice = 12);
bool login(SchoolData& data, Role role, User& user);
void changePassword(SchoolData& data, const User& user);
void showLoginHistory(SchoolData& data, const User& user);

const CourseDetails* selectCourse(const SchoolData& data, const User& actor, const string& action);
void printStudentGrades(const SchoolData& data, const Student& student);
void importGrades(SchoolData& data, const User& user,
                  const std::vector<std::string>& classIds = {});

// 把账号或课程编号转换成可安全用于目录和文件名的字符。
std::string fileKey(const std::string& id);

}  // namespace sms
