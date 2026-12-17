#include "Grade.h"

#include "Common.h"
#include "InputValidation.h"

#include <filesystem>
#include <fstream>
#include <sstream>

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

}  // namespace sms
