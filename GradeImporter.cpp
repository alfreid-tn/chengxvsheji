#include "GradeImporter.h"

#include "Common.h"
#include "Student.h"

#include <fstream>

namespace sms {
namespace {

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (const char ch : line) {
        if (ch == '|') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

bool allDigits(const std::string& s) {
    if (s.empty()) return false;
    for (const char ch : s)
        if (ch < '0' || ch > '9') return false;
    return true;
}

std::string linePrefix(int lineNo) {
    return "第 " + std::to_string(lineNo) + " 行：";
}

}  // namespace

GradeImporter::GradeImporter(GradeRepository& grades,
                             const StudentRepository& students,
                             const SubjectRepository& subjects)
    : grades_(grades), students_(students), subjects_(subjects) {}

GradeImportResult GradeImporter::importFromFile(const std::string& path) {
    GradeImportResult result;
    std::ifstream in(path);
    if (!in) {
        result.errors.push_back("无法打开成绩文件：" + path);
        return result;
    }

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

        if (!students_.find(id)) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "学号不存在：" + id);
            continue;
        }
        if (!subjects_.all().empty() && !subjects_.contains(subject)) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "科目不在科目表中：" + subject);
            continue;
        }
        if (subject.empty()) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "科目不能为空");
            continue;
        }
        if (!allDigits(scoreText)) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "成绩必须是非负整数：" + scoreText);
            continue;
        }

        int score = 0;
        try {
            score = std::stoi(scoreText);
        } catch (...) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "成绩数值过大：" + scoreText);
            continue;
        }
        if (!isValidScore(score)) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "成绩超出 0-100 范围：" + scoreText);
            continue;
        }

        const bool existed = grades_.find(id, subject) != nullptr;
        if (!grades_.upsert({id, subject, score})) {
            ++result.failed;
            result.errors.push_back(linePrefix(lineNo) + "写入失败");
            continue;
        }
        if (existed) ++result.updated;
        else ++result.added;
    }

    if (result.added + result.updated > 0 && !grades_.save()) {
        result.errors.push_back("保存失败，请检查 data/grades.txt 是否可写。");
    }
    return result;
}

}  // namespace sms
