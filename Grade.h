#pragma once
// 成绩数据层：grades.txt（学号|科目|成绩）与 subjects.txt（科目列表）
#include <string>
#include <vector>

namespace sms {

struct Grade {
    std::string studentId;
    std::string subject;
    int score = 0;
};

// 合法成绩区间 0-100（整数）
bool isValidScore(int score);

class GradeRepository {
public:
    explicit GradeRepository(std::string path);

    bool load();
    bool save() const;

    const std::vector<Grade>& all() const { return grades_; }
    const Grade* find(const std::string& studentId, const std::string& subject) const;

    // 存在则覆盖成绩，不存在则追加
    bool upsert(const Grade& g);
    bool remove(const std::string& studentId, const std::string& subject);

private:
    std::string path_;
    std::vector<Grade> grades_;
};

class SubjectRepository {
public:
    explicit SubjectRepository(std::string path);

    bool load();
    const std::vector<std::string>& all() const { return subjects_; }
    bool contains(const std::string& subject) const;

private:
    std::string path_;
    std::vector<std::string> subjects_;
};

}  // namespace sms
