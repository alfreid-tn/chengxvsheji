#include "PersonalGradeExport.h"

#include <filesystem>
#include <fstream>
#include <sstream>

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

    ostringstream report;
    report << "个人成绩单\n学号：" << studentId << '\n';
    report << "课程编号\t课程名称\t成绩\n";

    bool hasGrade = false;
    for (const PersonalGradeRow& grade : grades) {
        if (grade.studentId != studentId) {
            continue;
        }
        if (!courseId.empty() && grade.courseId != courseId) {
            continue;
        }
        report << grade.courseId << '\t' << grade.courseName
               << '\t' << grade.score << '\n';
        hasGrade = true;
    }

    // 先确认有成绩，再打开文件。筛选不到时不会覆盖原有成绩单。
    if (!hasGrade) {
        error = courseId.empty() ? "暂无本人已录入成绩。"
                                 : "该科目暂无本人已录入成绩。";
        return false;
    }

    // 完整写出后再替换正式文件，写入失败时原有成绩单仍可用。
    const string tempPath = filePath + ".tmp";
    ofstream output(tempPath);
    if (!output) {
        error = "无法打开导出文件，请检查保存路径。";
        return false;
    }

    output << report.str();
    output.close();
    error_code fileError;
    if (!output) {
        filesystem::remove(tempPath, fileError);
        error = "成绩单写入失败，请检查保存位置。";
        return false;
    }

    filesystem::rename(tempPath, filePath, fileError);
    if (fileError) {
        filesystem::remove(tempPath, fileError);
        error = "无法保存成绩单，请检查保存路径。";
        return false;
    }
    return true;
}

}  // namespace sms
