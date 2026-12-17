#include <iostream>
#include <vector>
#include <string>
using namespace std;

namespace sms {

struct Student {
    string id;
    string name;
    string gender;
    string grade;
    string classId;
    string phone;
};


struct Teacher {
    string num;
    string name;
};


struct Course {
    string num;
    string name;
    double credit;
};

struct Score {
    string studentId;
    string courseNum;
    int score = 0;
};

vector<Student> students;
vector<Course> courses;
vector<Score> scores;

// 按学号 + 课程编号找一条成绩，找不到返回 nullptr
const Score* findScore(const string& sid, const string& courseNum) {
    for (const auto& sc : scores)
        if (sc.studentId == sid && sc.courseNum == courseNum) return &sc;
    return nullptr;
}

// 找学生下标，找不到返回 -1
int findStudentIndex(const string& sid) {
    for (size_t i = 0; i < students.size(); ++i)
        if (students[i].id == sid) return (int)i;
    return -1;
}

// 课程是否存在
bool courseExists(const string& courseNum) {
    for (const auto& c : courses)
        if (c.num == courseNum) return true;
    return false;
}

// 录入成绩：学生/课程必须存在，成绩 0~100，该课程成绩不可重复
bool addScore(const string& sid, const string& courseNum, int score) {
    if (score < 0 || score > 100) {
        cout << "录入失败：成绩越界!\n";
        return false;
    }
    if (findScore(sid, courseNum)) {
        cout << "录入失败：该课程成绩已存在\n";
        return false;
    }
    scores.push_back({sid, courseNum, score});
    cout << "录入成功\n";
    return true;
}

// 改分：0~100；找不到该生该课程成绩则提示；越界不改原记录
bool updateScore(const string& sid, const string& courseNum, int newScore) {
    if (newScore < 0 || newScore > 100) {
        cout << "改分失败：成绩越界！\n";
        return false;
    }
    for (auto& sc : scores) {
        if (sc.studentId == sid && sc.courseNum == courseNum) {
            sc.score = newScore;
            cout << "改分成功，新分数：" << newScore << "\n";
            return true;
        }
    }
    cout << "改分失败：找不到该学生该课程成绩\n";
    return false;
}

// 按学号查询该生全部课程成绩
void findScoresByStudent(const string& sid) {
    int idx = findStudentIndex(sid);
    if (idx < 0) {
        cout << "查询失败：没有该学生\n";
        return;
    }
    const Student& s = students[idx];
    cout << "查询结果：学号 " << s.id << "，姓名 " << s.name
         << "，班级 " << s.classId << "\n";
    bool any = false;
    for (const auto& c : courses) {
        const Score* sc = findScore(sid, c.num);
        if (sc) {
            cout << "  " << c.num << " " << c.name << "：" << sc->score << "\n";
            any = true;
        }
    }
    if (!any) cout << "  （暂无成绩）\n";
}

// 读一行成绩，非整数时 ok 置 false，避免崩在 stoi 上
int readScore(bool& ok) {
    string line;
    getline(cin, line);
    try {
        int v = stoi(line);
        ok = true;
        return v;
    } catch (...) {
        ok = false;
        return 0;
    }
}

// 教师菜单：查看本班、录分/改分、按学号查询；只能操作本班级
void teacherMenu(const string& myClass) {
    string choice;
    while (true) {
        cout << "\n--- 教师菜单（班级 " << myClass << "）---\n";
        cout << "1. 查看本班成绩  2. 录入/修改成绩  3. 按学号查询  0. 返回\n";
        cout << "请选择：";
        getline(cin, choice);

        if (choice == "0") return;

        if (choice == "1") {
            bool has = false;
            for (const auto& s : students) {
                if (s.classId == myClass) { findScoresByStudent(s.id); has = true; }
            }
            if (!has) cout << "本班暂无学生。\n";
        } else if (choice == "3") {
            string sid;
            cout << "要查询的学号：";
            getline(cin, sid);
            int idx = findStudentIndex(sid);
            if (idx < 0) { cout << "找不到该学生。\n"; continue; }
            if (students[idx].classId != myClass) {
                cout << "无权查询其他班级的学生。\n";
                continue;
            }
            findScoresByStudent(sid);
        } else if (choice == "2") {
            string sid;
            cout << "请输入学生学号：";
            getline(cin, sid);
            int idx = findStudentIndex(sid);
            if (idx < 0) { cout << "找不到该学生。\n"; continue; }
            if (students[idx].classId != myClass) {
                cout << "无权操作其他班级的学生。\n";
                continue;
            }

            string cnum;
            cout << "请输入课程编号：";
            getline(cin, cnum);
            if (!courseExists(cnum)) { cout << "找不到该课程。\n"; continue; }

            bool ok = false;
            cout << "请输入成绩（0~100）：";
            int score = readScore(ok);
            if (!ok) { cout << "成绩需为整数，本次未修改。\n"; continue; }

            // 已有成绩走改分，否则走录入；越界时两个函数都会拒绝，原记录保留
            if (findScore(sid, cnum)) updateScore(sid, cnum, score);
            else addScore(sid, cnum, score);
        } else {
            cout << "输入无效，请重新选择。\n";
        }
    }
}

// 学生菜单：只能查看本人成绩
void studentMenu(const string& myId) {
    string choice;
    while (true) {
        cout << "\n--- 学生菜单（本人 " << myId << "）---\n";
        cout << "1. 查看本人成绩  0. 返回\n";
        cout << "请选择：";
        getline(cin, choice);

        if (choice == "0") return;
        if (choice == "1") findScoresByStudent(myId);
        else cout << "输入无效，请重新选择。\n";
    }
}

}  // namespace sms

int main() {
    using namespace sms;

    // 种子数据：初始样例成绩 59
    students.push_back({"S001", "小明", "男", "2025级", "计算机2508", "13800000000"});
    courses.push_back({"C001", "高等数学", 5.0});
    courses.push_back({"C002", "大学英语", 2.0});
    scores.push_back({"S001", "C001", 59});

    string role;
    while (true) {
        cout << "\n===== 成绩管理系统 =====\n";
        cout << "1. 教师登录  2. 学生登录  0. 退出\n";
        cout << "请选择：";
        getline(cin, role);

        if (role == "0") break;
        if (role == "1") teacherMenu("计算机2508");
        else if (role == "2") studentMenu("S001");
        else cout << "输入无效，请重新选择。\n";
    }
    return 0;
}
