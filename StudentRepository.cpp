#include "Student.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace sms {
namespace {

std::vector<std::string> split(const std::string& line) {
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

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool inClassList(const std::vector<std::string>& list, const std::string& cls) {
    if (list.empty()) return true;  // 未限制班级
    return std::find(list.begin(), list.end(), cls) != list.end();
}

bool hasIllegalChar(const std::string& s) {
    return s.find('|') != std::string::npos ||
           s.find('\n') != std::string::npos ||
           s.find('\r') != std::string::npos;
}

}  // namespace

bool validateStudent(const Student& s, std::string& error) {
    if (s.id.empty()) { error = "学号不能为空。"; return false; }
    if (s.name.empty()) { error = "姓名不能为空。"; return false; }
    if (s.grade.empty()) { error = "年级不能为空。"; return false; }
    if (s.classId.empty()) { error = "班级不能为空。"; return false; }
    if (s.phone.empty()) { error = "联系方式不能为空。"; return false; }
    if (hasIllegalChar(s.id) || hasIllegalChar(s.name) || hasIllegalChar(s.gender) ||
        hasIllegalChar(s.grade) || hasIllegalChar(s.classId) || hasIllegalChar(s.phone)) {
        error = "字段中不能包含竖线字符 | 或换行。";
        return false;
    }
    if (s.gender != "男" && s.gender != "女") {
        error = "性别只能填「男」或「女」。";
        return false;
    }
    for (const char ch : s.phone) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            error = "联系方式只能填数字。";
            return false;
        }
    }
    if (s.phone.size() < 6 || s.phone.size() > 15) {
        error = "联系方式长度应为 6~15 位数字。";
        return false;
    }
    return true;
}

StudentRepository::StudentRepository(std::string path) : path_(std::move(path)) {}

bool StudentRepository::load() {
    students_.clear();
    std::ifstream in(path_);
    if (!in) return true;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto f = split(line);
        if (f.size() < 6) continue;

        Student s;
        s.id = f[0];
        s.name = f[1];
        s.gender = f[2];
        s.grade = f[3];
        s.classId = f[4];
        s.phone = f[5];
        students_.push_back(std::move(s));
    }
    return true;
}

bool StudentRepository::save() const {
    std::ofstream out(path_, std::ios::trunc);
    if (!out) return false;
    out << "# 学生档案 | id|name|gender|grade|classId|phone\n";
    for (const auto& s : students_) {
        out << s.id << '|' << s.name << '|' << s.gender << '|' << s.grade << '|'
            << s.classId << '|' << s.phone << '\n';
    }
    return static_cast<bool>(out);
}

const Student* StudentRepository::find(const std::string& id) const {
    for (const auto& s : students_)
        if (s.id == id) return &s;
    return nullptr;
}

Student* StudentRepository::find(const std::string& id) {
    for (auto& s : students_)
        if (s.id == id) return &s;
    return nullptr;
}

std::vector<const Student*> StudentRepository::search(const std::string& keyword) const {
    return search(keyword, {});
}

std::vector<const Student*> StudentRepository::inClasses(
    const std::vector<std::string>& classIds) const {
    std::vector<const Student*> out;
    for (const auto& s : students_)
        if (inClassList(classIds, s.classId)) out.push_back(&s);
    return out;
}

std::vector<const Student*> StudentRepository::search(
    const std::string& keyword, const std::vector<std::string>& classIds) const {
    std::vector<const Student*> hits;
    const std::string key = lower(keyword);
    for (const auto& s : students_) {
        if (!inClassList(classIds, s.classId)) continue;
        if (keyword.empty() || lower(s.id).find(key) != std::string::npos ||
            lower(s.name).find(key) != std::string::npos) {
            hits.push_back(&s);
        }
    }
    return hits;
}

bool StudentRepository::update(const Student& updated) {
    Student* target = find(updated.id);
    if (!target) return false;
    *target = updated;
    return true;
}

}  // namespace sms
