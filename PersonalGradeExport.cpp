#include "PersonalGradeExport.h"
#include <fstream>
using namespace std;

namespace sms {

bool exportPersonalGrades(const vector<PersonalGradeRow>& grades,
                          const string& studentId,
                          const string& courseId,
                          const string& filePath,
                          string& error) {
    error.clear();
    if (studentId.empty()) {
        error = "无法导出：缺少当前学生的学号。";
        return false;
    }

    vector<PersonalGradeRow> selectedGrades;
    for (const PersonalGradeRow& grade : grades) {
        if (grade.studentId != studentId) {
            continue;
        }
        if (!courseId.empty() && grade.courseId != courseId) {
            continue;
        }
        selectedGrades.push_back(grade);
    }

    // 先确认有成绩，再打开文件。筛选不到时不会覆盖原有成绩单。
    if (selectedGrades.empty()) {
        error = courseId.empty() ? "暂无本人已录入成绩。"
                                 : "该科目暂无本人已录入成绩。";
        return false;
    }

    ofstream output(filePath);
    if (!output) {
        error = "无法打开导出文件，请检查保存路径。";
        return false;
    }

    output << "个人成绩单\n学号：" << studentId << '\n';
    output << "课程编号\t课程名称\t成绩\n";
    for (const PersonalGradeRow& grade : selectedGrades) {
        output << grade.courseId << '\t' << grade.courseName
               << '\t' << grade.score << '\n';
    }
    output.close();
    if (!output) {
        error = "成绩单写入失败，请检查保存位置。";
        return false;
    }
    return true;
}

}  // namespace sms
