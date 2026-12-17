#include "PersonalGradeExport.h"

#include <iostream>

using namespace std;

int main() {
    // 模拟已经登录 S001。正式菜单从当前登录账号取学号。
    const string currentStudentId = "S001";
    const vector<sms::PersonalGradeRow> grades = {
        {"S001", "C001", "高等数学", 60},
        {"S001", "C002", "大学英语", 0},
        {"S002", "C001", "高等数学", 95},
    };

    cout << "请输入课程编号，直接回车导出全部成绩：";
    string courseId;
    if (!getline(cin, courseId)) {
        return 1;
    }

    const string filePath = courseId.empty() ? "personal_grades_all.txt"
                                            : "personal_grades_course.txt";
    string error;
    if (!sms::exportPersonalGrades(grades, currentStudentId, courseId, filePath, error)) {
        cerr << error << '\n';
        return 1;
    }

    cout << "成绩单已保存到 " << filePath << '\n';
    return 0;
}
