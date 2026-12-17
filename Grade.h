#pragma once
// 成绩数据层：scores.txt 和 courses.txt。Grade::subject 存课程编号。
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

    std::vector<const Grade*> byStudent(const std::string& studentId) const;

    // 存在则覆盖成绩，不存在则追加
    bool upsert(const Grade& g);
    bool remove(const std::string& studentId, const std::string& subject);

private:
    std::string path_;
    std::vector<Grade> grades_;
};

struct CourseDetails {
    std::string id;
    std::string name;
    double credit;
};

class SubjectRepository {
public:
    explicit SubjectRepository(std::string path);

    bool load();
    const std::vector<std::string>& all() const { return subjects_; }
    const CourseDetails* find(const std::string& idOrName) const;
    std::string label(const std::string& id) const;
    bool contains(const std::string& subject) const;

private:
    std::string path_;
    std::vector<std::string> subjects_;
    std::vector<CourseDetails> courses_;
};

}  // namespace sms
