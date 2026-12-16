#pragma once

#include <string>
#include <vector>

namespace sms {

using std::string;
using std::vector;

// 一行已录入的成绩。导出时会根据学号和课程号筛选。
struct PersonalGradeRow {
    string studentId;
    string courseId;
    string courseName;
    int score;
};

// studentId 由学生菜单从当前登录账号取得。
// courseId 为空时导出全部科目，否则只导出指定科目。
bool exportPersonalGrades(const vector<PersonalGradeRow>& grades,
                          const string& studentId,
                          const string& courseId,
                          const string& filePath,
                          string& error);

}  // namespace sms
