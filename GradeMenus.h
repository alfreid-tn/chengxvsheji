#pragma once

#include "Grade.h"
#include "OperationLog.h"
#include "Student.h"
#include "User.h"

#include <filesystem>

namespace sms {

// 三个角色共用同一组成绩、课程和学生仓储。
class GradeMenus {
public:
    GradeMenus(const StudentRepository& students, GradeRepository& grades,
               const SubjectRepository& courses, const OperationLog& log,
               std::filesystem::path exportRoot, std::filesystem::path chartTemplate);

    void showStudentGrades(const Student& student) const;
    void showStudentRank(const Student& student) const;
    void exportStudentGrades(const Student& student) const;

    void recordGrade(const User& teacher, const std::vector<std::string>& classIds);
    void showClassRank(const std::string& classId) const;
    void showClassStats(const std::string& classId) const;
    void showClassDistribution(const User& teacher, const std::string& classId) const;
    void exportTeacherReports(const User& teacher, const std::vector<std::string>& classIds) const;

private:
    const CourseDetails* selectCourse(const std::string& prompt) const;

    const StudentRepository& students_;
    GradeRepository& grades_;
    const SubjectRepository& courses_;
    const OperationLog& log_;
    std::filesystem::path exportRoot_;
    std::filesystem::path chartTemplate_;
};

}  // namespace sms
