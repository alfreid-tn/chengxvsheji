#include "Grade.h"

#include "Common.h"
#include "Student.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace sms {
bool isValidScore(int score) { return score >= 0 && score <= 100; }

GradeRepository::GradeRepository(std::string path) : path_(std::move(path)) {}

bool GradeRepository::load() {
    grades_.clear();
    std::ifstream in(path_);
    if (!in) {
        std::error_code error;
        return !std::filesystem::exists(path_, error) && !error;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto f = splitFields(line);
        if (f.size() != 3) return false;
        int score = 0;
        if (!parseIntInRange(trim(f[2]), 0, 100, score)) return false;
        const std::string student = trim(f[0]), subject = trim(f[1]);
        if (find(student, subject) || !upsert({student, subject, score})) return false;
    }
    return in.eof();
}

bool GradeRepository::save() const {
    std::ostringstream out;
    out << "# 学号|课程编号|成绩\n";
    for (const auto& g : grades_) {
        out << g.studentId << '|' << g.subject << '|' << g.score << '\n';
    }
    return writeTextFile(path_, out.str());
}

const Grade* GradeRepository::find(const std::string& studentId,
                                   const std::string& subject) const {
    for (const auto& g : grades_)
        if (g.studentId == studentId && g.subject == subject) return &g;
    return nullptr;
}

std::vector<const Grade*> GradeRepository::byStudent(const std::string& studentId) const {
    std::vector<const Grade*> found;
    for (const auto& grade : grades_) {
        if (grade.studentId == studentId) found.push_back(&grade);
    }
    return found;
}

bool GradeRepository::upsert(const Grade& g) {
    if (g.studentId.empty() || g.subject.empty() || !isValidScore(g.score)) return false;
    for (auto& cur : grades_) {
        if (cur.studentId == g.studentId && cur.subject == g.subject) {
            cur.score = g.score;
            return true;
        }
    }
    grades_.push_back(g);
    return true;
}

bool GradeRepository::remove(const std::string& studentId, const std::string& subject) {
    for (auto it = grades_.begin(); it != grades_.end(); ++it) {
        if (it->studentId == studentId && it->subject == subject) {
            grades_.erase(it);
            return true;
        }
    }
    return false;
}

SubjectRepository::SubjectRepository(std::string path) : path_(std::move(path)) {}

bool SubjectRepository::load() {
    subjects_.clear();
    courses_.clear();
    std::ifstream in(path_);
    if (!in) {
        std::error_code error;
        return !std::filesystem::exists(path_, error) && !error;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto fields = splitFields(line);
        CourseDetails course{trim(fields[0]), trim(fields[0]), 1};
        if (fields.size() == 3) {
            course.name = trim(fields[1]);
            if (!parseNonNegativeNumber(trim(fields[2]), course.credit)) return false;
        } else if (fields.size() != 1) {
            return false;
        }
        if (course.id.empty() || course.name.empty() || contains(course.id)) return false;
        subjects_.push_back(course.id);
        courses_.push_back(course);
    }
    return in.eof();
}

const CourseDetails* SubjectRepository::find(const std::string& idOrName) const {
    const CourseDetails* nameMatch = nullptr;
    bool ambiguous = false;
    for (const auto& course : courses_) {
        if (course.id == idOrName) return &course;
        if (course.name == idOrName) {
            if (nameMatch) ambiguous = true;
            nameMatch = &course;
        }
    }
    return ambiguous ? nullptr : nameMatch;
}

std::string SubjectRepository::label(const std::string& id) const {
    const auto* course = find(id);
    if (!course || course->id == course->name) return id;
    return id + " " + course->name;
}

bool SubjectRepository::contains(const std::string& subject) const {
    for (const auto& id : subjects_) {
        if (id == subject) return true;
    }
    return false;
}

// ==================== 批量导入成绩 ====================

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

    // 先修改副本，整次导入保存成功后才更新系统成绩。
    GradeRepository pending = grades_;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const std::vector<std::string> f = splitFields(line);
        const std::string prefix = "第 " + std::to_string(lineNo) + " 行：";
        if (f.size() != 3) {
            ++result.failed;
            result.errors.push_back(prefix +
                                    "字段应为 3 个（学号|科目|成绩）");
            continue;
        }

        const std::string id = trim(f[0]);
        const std::string subject = trim(f[1]);
        const std::string scoreText = trim(f[2]);

        // 教师只能导入所辖班级，管理员的班级列表为空，表示全校。
        const Student* student = students_.find(id);
        bool allowed = classIds_.empty();
        if (student) {
            for (const std::string& classId : classIds_) {
                if (student->classId == classId) {
                    allowed = true;
                    break;
                }
            }
        }
        if (!student || !allowed) {
            ++result.failed;
            result.errors.push_back(prefix + "学号不存在或不在可管理班级：" + id);
            continue;
        }
        const CourseDetails* course = subjects_.find(subject);
        if (!course) {
            ++result.failed;
            result.errors.push_back(prefix + "课程不存在或名称不唯一：" + subject);
            continue;
        }
        int score;
        if (!parseIntInRange(scoreText, 0, 100, score)) {
            ++result.failed;
            result.errors.push_back(prefix + "成绩必须是 0 到 100 的整数：" + scoreText);
            continue;
        }

        const bool existed = pending.find(id, course->id) != nullptr;
        if (!pending.upsert({id, course->id, score})) {
            ++result.failed;
            result.errors.push_back(prefix + "写入失败");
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
