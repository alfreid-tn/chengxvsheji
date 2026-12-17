#include "GradeImporter.h"

#include "Common.h"
#include "InputValidation.h"
#include "Student.h"

#include <algorithm>
#include <fstream>
#include <utility>

namespace sms {
namespace {

std::string linePrefix(int lineNo) {
    return "第 " + std::to_string(lineNo) + " 行：";
}

}  // namespace

GradeImporter::GradeImporter(GradeRepository& grades,
                             const StudentRepository& students,
                             const SubjectRepository& subjects,
                             std::vector<std::string> classIds)
    : grades_(grades), students_(students), subjects_(subjects), classIds_(std::move(classIds)) {}

GradeImportResult GradeImporter::importFromFile(const std::string& path) {
    GradeImportResult result;
    std::ifstream in(path);
    if (!in) {
        result.errors.push_back("无法打开成绩文件：" + path);
        return result;
    }

    GradeRepository pending = grades_;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto f = splitFields(line);
        if (f.size() != 3) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) +
                                    "字段应为 3 个（学号|科目|成绩）");
            continue;
        }

        const std::string id = trim(f[0]);
        const std::string subject = trim(f[1]);
        const std::string scoreText = trim(f[2]);

        const Student* student = students_.find(id);
        if (!student || (!classIds_.empty() &&
            std::find(classIds_.begin(), classIds_.end(), student->classId) == classIds_.end())) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "学号不存在或不在可管理班级：" + id);
            continue;
        }
        const CourseDetails* course = subjects_.find(subject);
        if (!course) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "课程不存在或名称不唯一：" + subject);
            continue;
        }
        int score;
        if (!parseIntInRange(scoreText, 0, 100, score)) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "成绩必须是 0 到 100 的整数：" + scoreText);
            continue;
        }

        const bool existed = pending.find(id, course->id) != nullptr;
        if (!pending.upsert({id, course->id, score})) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "写入失败");
            continue;
        }
        if (existed) ++result.updated;
        else ++result.added;
    }

    if (!in.eof() || (result.added + result.updated > 0 && !pending.save())) {
        result.errors.push_back("批量导入未保存，请检查导入文件和 scores.txt。");
        result.failed += result.added + result.updated;
        result.added = 0;
        result.updated = 0;
    } else {
        grades_ = std::move(pending);
    }
    return result;
}

}  // namespace sms
