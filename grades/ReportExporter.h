#pragma once
// 进阶需求 1（下半）：五类报表导出
// 输出：exports/<日期>/<类别>/<类别>_<YYYYMMDD_HHMMSS>.txt
#include "Grade.h"

#include <string>
#include <vector>

namespace sms {

class StudentRepository;
class OperationLog;

class ReportExporter {
public:
    ReportExporter(const StudentRepository& students,
                   const GradeRepository& grades,
                   const SubjectRepository& subjects,
                   std::string exportRoot,
                   const OperationLog* log,
                   std::vector<std::string> classIds = {});

    // 以下方法返回生成文件的路径；失败返回空字符串
    std::string exportStudentInfo(const std::string& stamp);
    std::string exportGradeSheet(const std::string& stamp);
    std::string exportRanking(const std::string& stamp);
    std::string exportStatistics(const std::string& stamp);
    std::string exportLogs(const std::string& stamp);

    // 一次生成五类，返回成功生成的文件路径列表
    std::vector<std::string> exportAll(const std::string& stamp);

private:
    std::string writeReport(const std::string& category,
                            const std::string& stamp,
                            const std::string& content) const;
    std::vector<std::string> subjectList() const;

    const StudentRepository& students_;
    const GradeRepository& grades_;
    const SubjectRepository& subjects_;
    std::string exportRoot_;
    const OperationLog* log_;
    std::vector<std::string> classIds_;
};

}  // namespace sms
