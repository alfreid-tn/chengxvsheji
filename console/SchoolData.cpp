#include "SchoolData.h"

#include <iostream>

namespace sms {

SchoolData::SchoolData(const std::filesystem::path& dataDirectory)
    : directory(dataDirectory),
      users((directory / "users.txt").string()),
      students((directory / "students.txt").string()),
      classes((directory / "classes.txt").string()),
      grades((directory / "scores.txt").string()),
      courses((directory / "courses.txt").string()),
      log((directory / "logs.txt").string()),
      auth(users, (directory / "login_records.txt").string()) {}

bool SchoolData::load() {
    if (!users.load() || !students.load() || !classes.load() ||
        !courses.load() || !grades.load()) {
        return false;
    }

    for (const Grade& grade : grades.all()) {
        if (!students.find(grade.studentId) || !courses.contains(grade.subject)) {
            std::cerr << "scores.txt 引用了不存在的学号或课程编号。\n";
            return false;
        }
    }
    return true;
}

}  // namespace sms
