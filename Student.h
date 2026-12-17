#pragma once
// 学生档案（students.txt）：与账号表 users.txt 分开维护。
// 档案只存业务信息，账号管登录，删账号不影响档案。
#include <string>
#include <vector>

namespace sms {

struct Student {
    std::string id;       // 学号，与 users.txt 的 id 对应
    std::string name;
    std::string gender;   // 男 / 女
    std::string grade;    // 2023级
    std::string classId;  // 计算机2301班
    std::string phone;
};

bool validateStudent(const Student& student, std::string& error);

class StudentRepository {
public:
    explicit StudentRepository(std::string path);

    bool load();
    bool save() const;

    const std::vector<Student>& all() const { return students_; }
    const Student* find(const std::string& id) const;
    Student* find(const std::string& id);

    // 模糊检索：学号或姓名包含关键字即命中（不区分大小写）
    std::vector<const Student*> search(const std::string& keyword) const;
    std::vector<const Student*> search(const std::string& keyword,
                                       const std::vector<std::string>& classIds) const;
    std::vector<const Student*> inClasses(const std::vector<std::string>& classIds) const;

    // 教师需求 2：只允许改档案字段，id 不可改（改学号等于换人）
    bool update(const Student& updated);

private:
    std::string path_;
    std::vector<Student> students_;
};

}  // namespace sms
