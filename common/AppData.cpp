#include "AppData.h"

#include "AuthService.h"
#include "Common.h"
#include "Grade.h"
#include "PasswordHasher.h"
#include "UserRepository.h"

#include <set>
#include <sstream>

using namespace std;

namespace sms {
namespace {

namespace fs = filesystem;

bool createAccount(UserRepository& users, const string& id, const string& name,
                   Role role, const string& password) {
    const string salt = PasswordHasher::makeSalt();
    return users.add({id, name, role, salt, PasswordHasher::hash(password, salt),
                      true, nowTimestamp()});
}

}  // namespace

bool prepareDataDirectory(const fs::path& directory) {
    fs::create_directories(directory);
    const string coursesPath = (directory / "courses.txt").string();
    const string scoresPath = (directory / "scores.txt").string();
    const bool needCourses = !fs::exists(coursesPath);
    const bool needScores = !fs::exists(scoresPath);
    if (!needCourses && !needScores) return true;

    GradeRepository scores((directory / (needScores ? "grades.txt" : "scores.txt")).string());
    if (!scores.load()) return false;

    if (needCourses) {
        SubjectRepository legacy((directory / "subjects.txt").string());
        if (!legacy.load()) return false;
        ostringstream courses;
        courses << "# 课程编号|课程名称|学分\n";
        set<string> ids;
        for (const auto& id : legacy.all()) {
            const auto* course = legacy.find(id);
            courses << course->id << '|' << course->name << '|' << course->credit << '\n';
            ids.insert(id);
        }
        for (const auto& grade : scores.all()) {
            if (ids.insert(grade.subject).second) {
                courses << grade.subject << '|' << grade.subject << "|1\n";
            }
        }
        if (!writeTextFile(coursesPath, courses.str())) return false;
    }

    if (needScores) {
        SubjectRepository courses(coursesPath);
        if (!courses.load()) return false;
        GradeRepository converted(scoresPath);
        for (const auto& grade : scores.all()) {
            const auto* course = courses.find(grade.subject);
            if (!course || converted.find(grade.studentId, course->id) ||
                !converted.upsert({grade.studentId, course->id, grade.score})) return false;
        }
        if (!converted.save()) return false;
    }
    return true;
}

bool seedDemoData(const fs::path& directory) {
    // 只有空目录可首次生成演示资料。再次运行演示时直接使用已写入的数据。
    const auto marker = directory / ".demo";
    if (fs::is_regular_file(marker)) return true;
    fs::create_directories(directory);
    if (!fs::is_empty(directory)) return false;

    const auto stage = directory / ".demo-setup";
    if (!fs::create_directory(stage)) return false;
    const auto write = [&](const string& file, const string& content) {
        return writeTextFile((stage / file).string(), content);
    };

    UserRepository users((stage / "users.txt").string());
    bool ok = createAccount(users, "A001", "演示管理员", Role::Admin, "Admin123") &&
              createAccount(users, "T001", "演示教师", Role::Teacher, "Teach123") &&
              createAccount(users, "S001", "演示学生甲", Role::Student, "Study123") &&
              users.save() &&
              write("classes.txt", "一班|T001\n二班|T002\n") &&
              write("students.txt", "S001|演示学生甲|女|2026级|一班|00000000001\n"
                                    "S002|演示学生乙|男|2026级|二班|00000000002\n"
                                    "S003|演示学生丙|女|2026级|一班|00000000003\n") &&
              write("courses.txt", "C001|高数|5\nC002|英语|2\nC003|C++|3\n") &&
              write("scores.txt", "S001|C001|59\nS001|C002|90\nS002|C001|95\nS003|C001|60\n") &&
              write(".demo", "synthetic demo data\n");
    std::error_code error;
    if (ok) {
        const vector<string> files{"classes.txt", "students.txt", "courses.txt", "scores.txt",
                                   "users.txt", ".demo"};
        vector<fs::path> installed;
        for (const auto& file : files) {
            fs::rename(stage / file, directory / file, error);
            if (error) {
                for (const auto& path : installed) fs::remove(path, error);
                ok = false;
                break;
            }
            installed.push_back(directory / file);
        }
    }
    fs::remove_all(stage, error);
    return ok;
}

bool initAdministrator(const fs::path& directory) {
    fs::create_directories(directory);
    UserRepository users((directory / "users.txt").string());
    if (!users.load() || !users.all().empty()) {
        cerr << "无法初始化。账号文件需要可读且为空。\n";
        return false;
    }
    const string id = readLine("管理员账号：");
    const string name = readLine("管理员姓名：");
    const string password = readLine("新密码（至少 6 位，包含字母和数字）：");
    const string confirmation = readLine("确认新密码：");
    string error;
    if (!cin || password != confirmation || !AuthService::isValidNewPassword(password, error)) {
        cerr << (error.empty() ? "两次密码不一致或输入已结束。" : error) << '\n';
        return false;
    }
    if (!createAccount(users, id, name, Role::Admin, password) || !users.save()) {
        cerr << "无法保存管理员账号，请检查输入和数据目录。\n";
        return false;
    }
    cout << "管理员账号已创建。\n";
    return true;
}

}  // namespace sms
