#pragma once
// 进阶需求 1（上半）：批量解析成绩 TXT 并逐行校验入库。
// 文件格式：每行 学号|科目|成绩 ，# 开头为注释，空行忽略。
#include "Grade.h"

#include <string>
#include <vector>

namespace sms {

class StudentRepository;

struct GradeImportResult {
    int added = 0;    // 新增的成绩记录数
    int updated = 0;  // 覆盖已有成绩的记录数
    int failed = 0;   // 被拒绝的行数
    std::vector<std::string> errors;  // 每条错误带行号
};

class GradeImporter {
public:
    GradeImporter(GradeRepository& grades,
                  const StudentRepository& students,
                  const SubjectRepository& subjects,
                  std::vector<std::string> classIds = {});

    GradeImportResult importFromFile(const std::string& path);

private:
    GradeRepository& grades_;
    const StudentRepository& students_;
    const SubjectRepository& subjects_;
    std::vector<std::string> classIds_;
};

}  // namespace sms
