#pragma once

#include "AuthService.h"
#include "ClassInfo.h"
#include "Grade.h"
#include "OperationLog.h"
#include "Student.h"
#include "UserRepository.h"

#include <filesystem>

namespace sms {

// 三个菜单共用这一份数据，教师改分后学生登录就能查到。
struct SchoolData {
    explicit SchoolData(const std::filesystem::path& dataDirectory);

    bool load();

    const std::filesystem::path directory;
    UserRepository users;
    StudentRepository students;
    ClassRepository classes;
    GradeRepository grades;
    SubjectRepository courses;
    OperationLog log;
    AuthService auth;
};

}  // namespace sms
