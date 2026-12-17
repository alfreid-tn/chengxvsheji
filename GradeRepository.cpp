#include "Grade.h"

#include "Common.h"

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

bool parseScore(const std::string& s, int& score) {
    if (s.empty()) return false;
    for (const char ch : s)
        if (ch < '0' || ch > '9') return false;
    try {
        score = std::stoi(s);
    } catch (...) {
        return false;
    }
    return score >= 0 && score <= 100;
}

}  // namespace

bool isValidScore(int score) { return score >= 0 && score <= 100; }

GradeRepository::GradeRepository(std::string path) : path_(std::move(path)) {}

bool GradeRepository::load() {
    grades_.clear();
    std::ifstream in(path_);
    if (!in) return true;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto f = splitFields(line);
        if (f.size() != 3) continue;
        int score = 0;
        if (!parseScore(trim(f[2]), score)) continue;
        grades_.push_back({trim(f[0]), trim(f[1]), score});
    }
    return true;
}

bool GradeRepository::save() const {
    std::ofstream out(path_, std::ios::trunc);
    if (!out) return false;
    out << "# 成绩表 | studentId|subject|score  （成绩 0-100 整数）\n";
    for (const auto& g : grades_) {
        out << g.studentId << '|' << g.subject << '|' << g.score << '\n';
    }
    return static_cast<bool>(out);
}

const Grade* GradeRepository::find(const std::string& studentId,
                                   const std::string& subject) const {
    for (const auto& g : grades_)
        if (g.studentId == studentId && g.subject == subject) return &g;
    return nullptr;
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
    std::ifstream in(path_);
    if (!in) return true;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        subjects_.push_back(line);
    }
    return true;
}

bool SubjectRepository::contains(const std::string& subject) const {
    for (const auto& s : subjects_)
        if (s == subject) return true;
    return false;
}

}  // namespace sms
