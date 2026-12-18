#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "Common.h"
#include "UserRepository.h"
#include "Student.h"
#include "Course.h"
#include "Score.h"
#include "AuthService.h"
#include "PasswordHasher.h"
#include "OperationLog.h"
#include "Ranking.h"
#include "Distribution.h"

using namespace sms;

static void ensureDataDir() {
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0755);
#endif
}

static void seedIfEmpty(UserRepository& users, StudentRepository& students,
                        CourseRepository& courses, ScoreRepository& scores) {
    if (users.all().empty()) {
        auto makeUser = [](const std::string& id, const std::string& name, Role role,
                           const std::string& classId, const std::string& pwd) {
            User u;
            u.id = id;
            u.name = name;
            u.role = role;
            u.classId = classId;
            u.salt = PasswordHasher::makeSalt();
            u.pwdHash = PasswordHasher::hash(pwd, u.salt);
            u.createdAt = nowTimestamp();
            return u;
        };
        users.add(makeUser("A001", "管理员", Role::Admin, "", "admin123"));
        users.add(makeUser("T001", "王老师", Role::Teacher, "计算机2508", "123456"));
        users.add(makeUser("S001", "小明", Role::Student, "计算机2508", "123456"));
    }
    if (students.all().empty()) {
        Student st;
        st.id = "S001"; st.name = "小明"; st.gender = "男";
        st.grade = "2025级"; st.classId = "计算机2508"; st.phone = "13800000000";
        students.add(st);
    }
    if (courses.all().empty()) {
        Course c1; c1.courseId = "C001"; c1.name = "高等数学"; c1.credit = 5.0;
        Course c2; c2.courseId = "C002"; c2.name = "大学英语"; c2.credit = 2.0;
        courses.add(c1);
        courses.add(c2);
    }
    if (scores.all().empty()) {
        scores.upsert("S001", "C001", 59);  // 场景初始分 59，之后由教师改成 60
    }
}

// 按学校的百分制成绩区间换算绩点。
static double scoreToGpa(int score) {
    if (score > 100) return 0.0;
    if (score >= 90) return 4.0;
    if (score >= 85) return 3.7;
    if (score >= 81) return 3.3;
    if (score >= 78) return 3.0;
    if (score >= 75) return 2.7;
    if (score >= 71) return 2.3;
    if (score >= 68) return 2.0;
    if (score >= 65) return 1.7;
    if (score >= 61) return 1.3;
    if (score == 60) return 1.0;
    return 0.0;
}

// 展示个人信息时空字段兜底为 "—"，避免打印出空白
static const std::string& dash(const std::string& v) {
    static const std::string empty = "—";
    return v.empty() ? empty : v;
}

static void showScores(const Student& s, const CourseRepository& courses,
                       const ScoreRepository& scores) {
    int total = 0, n = 0;
    double creditSum = 0.0;   // 已录入科目的学分合计
    double gpaSum = 0.0;      // 单科绩点 × 学分 的累计
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "学号 " << s.id << "  姓名 " << s.name
              << "  性别 " << dash(s.gender) << "  年级 " << dash(s.grade)
              << "  班级 " << dash(s.classId) << "  电话 " << dash(s.phone) << "\n";
    for (const auto& c : courses.all()) {
        const Score* sc = scores.find(s.id, c.courseId);
        if (sc) {
            std::cout << "  " << c.courseId << " " << c.name << "：" << sc->score << '\n';
            total += sc->score;
            ++n;
            creditSum += c.credit;
            gpaSum += scoreToGpa(sc->score) * c.credit;
        } else {
            std::cout << "  " << c.courseId << " " << c.name << "：未录入\n";
        }
    }
    if (n > 0) {
        double average = static_cast<double>(total) / n;
        double gpa = creditSum > 0 ? gpaSum / creditSum : 0.0;
        std::cout << std::fixed << std::setprecision(2)
                  << "  总分：" << total << "  平均分：" << average
                  << "  总绩点：" << gpa << "\n";
    }
}

// 打印一张排名表；byCourse 为 true 时显示单科成绩
static void printRank(const std::vector<RankEntry>& entries, bool byCourse) {
    if (entries.empty()) {
        std::cout << "暂无排名数据。\n";
        return;
    }
    std::cout << std::fixed << std::setprecision(1);
    for (const auto& e : entries) {
        std::cout << "第 " << e.rank << " 名  " << e.student->id
                  << " " << e.student->name;
        if (byCourse) {
            std::cout << "  单科：" << e.courseScore;
        } else {
            std::cout << "  总分：" << e.total << "  平均分：" << e.average;
        }
        std::cout << "\n";
    }
}

// 询问排序方向，默认降序
static RankOrder askRankOrder() {
    std::string o = readLine("排序：1.降序 2.升序（直接回车默认降序）：");
    return o == "2" ? RankOrder::Asc : RankOrder::Desc;
}

static int readInt(const std::string& prompt, bool& ok) {
    std::string s = readLine(prompt);
    if (s.empty()) {
        ok = false;
        return 0;
    }
    if (!allDigits(s)) {  // 必须纯数字，拦截 "12abc" 这类混合输入
        ok = false;
        return 0;
    }
    try {
        int v = std::stoi(s);
        ok = true;
        return v;
    } catch (...) {
        ok = false;
        return 0;
    }
}

// 校验学号/课程号等字段：非空且不超长；通过返回 true
static bool checkField(const std::string& label, const std::string& s) {
    if (s.empty()) {
        std::cout << label << "不能为空。\n";
        return false;
    }
    if (tooLong(s)) {
        std::cout << label << "过长（最多 32 位）。\n";
        return false;
    }
    return true;
}

// 校验教师是否有权访问指定学生：仅本班学生可访问。
// 跨班（或档案缺失班级）时给出提示并写一条越权日志，返回 false。
static bool checkOwnClass(const User& me, const Student* s,
                          const std::string& targetId,
                          const std::string& action, OperationLog& log) {
    if (s && s->classId == me.classId) return true;
    std::cout << "无权" << action << "其他班级的学生。\n";
    log.addlog(me.id, roleToChinese(me.role), "越权尝试" + action + "学生 " + targetId + "（非本班）");
    return false;
}

static void teacherMenu(const User& me,
                        StudentRepository& students, CourseRepository& courses,
                        ScoreRepository& scores, AuthService& auth, OperationLog& log) {
    if (me.classId.empty()) {
        std::cout << "当前教师账号未分配班级，暂无可用操作。\n";
        return;
    }
    while (true) {
        std::cout << "\n--- 教师菜单（" << me.name << " / 班级 " << me.classId << "）---\n";
        std::cout << "1. 查看本班成绩  2. 录入/修改成绩  3. 按学号查询\n";
        std::cout << "4. 按姓名/学号检索  5. 班级总分/平均分排名  6. 单科排名\n";
        std::cout << "7. 分数段分布  8. 修改密码  0. 返回\n";
        std::string choice = readLine("请选择：");

        if (choice == "0") return;

        if (choice == "1") {
            auto list = students.byClass(me.classId);
            if (list.empty()) { std::cout << "本班暂无学生档案。\n"; continue; }
            for (const Student* s : list) showScores(*s, courses, scores);
        } else if (choice == "3") {
            std::string sid = readLine("请输入要查询的学号：");
            if (!checkField("学号", sid)) continue;
            const Student* s = students.find(sid);
            if (!s) { std::cout << "找不到该学生。\n"; continue; }
            if (!checkOwnClass(me, s, sid, "查询", log)) continue;
            showScores(*s, courses, scores);
        } else if (choice == "4") {
            std::string kw = readLine("请输入姓名或学号关键字（直接回车列出本班全部）：");
            auto list = students.byClass(me.classId);
            std::vector<const Student*> hits;
            for (const Student* s : list) {
                if (kw.empty() ||
                    s->id.find(kw) != std::string::npos ||
                    s->name.find(kw) != std::string::npos)
                    hits.push_back(s);
            }
            if (hits.empty()) { std::cout << "本班未检索到匹配学生。\n"; continue; }
            for (const Student* s : hits) showScores(*s, courses, scores);
        } else if (choice == "5") {
            auto list = students.byClass(me.classId);
            RankOrder order = askRankOrder();
            auto rank = buildClassRank(list, scores, "", order);
            printRank(rank, false);
        } else if (choice == "6") {
            std::string cid = readLine("请输入课程编号：");
            if (!checkField("课程编号", cid)) continue;
            const Course* c = courses.find(cid);
            if (!c) { std::cout << "找不到该课程。\n"; continue; }
            auto list = students.byClass(me.classId);
            RankOrder order = askRankOrder();
            auto rank = buildClassRank(list, scores, cid, order);
            printRank(rank, true);
        } else if (choice == "7") {
            auto list = students.byClass(me.classId);
            if (list.empty()) { std::cout << "本班暂无学生档案。\n"; continue; }
            std::string cid = readLine("课程编号（直接回车统计全部科目）：");
            if (!cid.empty() && !checkField("课程编号", cid)) continue;
            ScoreDistribution d;
            if (cid.empty()) {
                d = buildAllDistribution(list, scores);
            } else {
                if (!courses.find(cid)) { std::cout << "找不到该课程。\n"; continue; }
                d = buildCourseDistribution(list, scores, cid);
            }
            printDistribution(d);
            if (exportDistributionJs(d, "web_ui/distribution.js")) {
                std::cout << "图表数据已导出到 web_ui/distribution.js，可在网页打开查看。\n";
            } else {
                std::cout << "图表数据导出失败，网页将使用内置演示数据。\n";
            }
        } else if (choice == "2") {
            std::string sid = readLine("请输入学生学号：");
            if (!checkField("学号", sid)) continue;
            const Student* s = students.find(sid);
            if (!s) { std::cout << "找不到该学生。\n"; continue; }
            if (!checkOwnClass(me, s, sid, "操作", log)) continue;
            std::string cid = readLine("请输入课程编号：");
            if (!checkField("课程编号", cid)) continue;
            if (!courses.find(cid)) { std::cout << "找不到该课程。\n"; continue; }
            bool ok = false;
            int score = readInt("请输入成绩（0~100）：", ok);
            if (!ok) { std::cout << "成绩需为整数，本次未修改。\n"; continue; }
            if (!scores.upsert(sid, cid, score)) {
                std::cout << "成绩需在 0~100 之间，原成绩保留不变。\n";
                continue;
            }
            std::cout << "已保存 " << sid << " " << cid << " 的成绩：" << score << "\n";
            log.addlog(me.id, roleToChinese(me.role), "录入/修改 " + sid + " " + cid + " 成绩为 " + std::to_string(score));
        } else if (choice == "8") {
            std::string oldPwd = readLine("请输入原密码：");
            std::string newPwd = readLine("请输入新密码（6~32 位）：");
            std::string err;
            if (auth.changePassword(me.id, oldPwd, newPwd, err)) {
                std::cout << "密码修改成功。\n";
                log.addlog(me.id, roleToChinese(me.role), "修改登录密码");
            } else {
                std::cout << "修改失败：" << err << "\n";
            }
        } else if (choice.empty()) {
            std::cout << "请输入有效选项。\n";
        } else {
            std::cout << "输入无效。\n";
        }
    }
}

static void studentMenu(const User& me, StudentRepository& students,
                        CourseRepository& courses, ScoreRepository& scores,
                        AuthService& auth, OperationLog& log) {
    const Student* s = students.find(me.id);
    while (true) {
        std::cout << "\n--- 学生菜单（" << me.name + "）---\n";
        std::cout << "1. 查看本人成绩  2. 修改密码  3. 查看登录记录\n";
        std::cout << "4. 班级总分/平均分排名  5. 单科排名  0. 返回\n";
        std::string choice = readLine("请选择：");

        if (choice == "0") return;

        if (choice == "1") {
            if (s) showScores(*s, courses, scores);
            else std::cout << "暂无本人档案。\n";
        } else if (choice == "2") {
            std::string oldPwd = readLine("请输入原密码：");
            std::string newPwd = readLine("请输入新密码（6~32 位）：");
            std::string err;
            if (auth.changePassword(me.id, oldPwd, newPwd, err)) {
                std::cout << "密码修改成功。\n";
                log.addlog(me.id, roleToChinese(me.role), "修改登录密码");
            } else {
                std::cout << "修改失败：" << err << "\n";
            }
        } else if (choice == "3") {
            auto history = auth.loginHistory(me.id);
            if (history.empty()) { std::cout << "暂无登录记录。\n"; continue; }
            for (const auto& r : history) {
                std::cout << r.time << "  " << (r.success ? "成功" : "失败") << "\n";
            }
        } else if (choice == "4") {
            if (!s) { std::cout << "暂无本人档案。\n"; continue; }
            auto list = students.byClass(s->classId);
            auto rank = buildClassRank(list, scores, "", RankOrder::Desc);
            printRank(rank, false);
        } else if (choice == "5") {
            if (!s) { std::cout << "暂无本人档案。\n"; continue; }
            std::string cid = readLine("请输入课程编号：");
            if (!checkField("课程编号", cid)) continue;
            if (!courses.find(cid)) { std::cout << "找不到该课程。\n"; continue; }
            auto list = students.byClass(s->classId);
            auto rank = buildClassRank(list, scores, cid, RankOrder::Desc);
            printRank(rank, true);
        } else if (choice.empty()) {
            std::cout << "请输入有效选项。\n";
        } else {
            std::cout << "输入无效。\n";
        }
    }
}

static void adminMenu(const User& actor, UserRepository& users, OperationLog& log) {
    while (true) {
        std::cout << "\n--- 管理员菜单 ---\n";
        std::cout << "1. 查看账号列表  2. 查看操作日志  0. 返回\n";
        std::string choice = readLine("请选择：");
        if (choice == "0") return;
        if (choice == "1") {
            for (const auto& u : users.all()) {
                std::cout << u.id << "  " << u.name << "  " << roleToChinese(u.role)
                          << "  " << (u.active ? "启用" : "禁用") << "\n";
            }
        } else if (choice == "2") {
            std::vector<std::string> lines;
            std::string error;
            if (!log.search(actor, "", "", lines, error)) std::cout << error << "\n";
            for (const auto& l : lines) std::cout << l << "\n";
        } else if (choice.empty()) {
            std::cout << "请输入有效选项。\n";
        } else {
            std::cout << "输入无效。\n";
        }
    }
}

int main() {
    initConsole();
    ensureDataDir();

    UserRepository users(resolveDataPath("users.txt"));
    StudentRepository students(resolveDataPath("students.txt"));
    CourseRepository courses(resolveDataPath("courses.txt"));
    ScoreRepository scores(resolveDataPath("scores.txt"));
    users.load();
    students.load();
    courses.load();
    scores.load();
    seedIfEmpty(users, students, courses, scores);

    AuthService auth(users, resolveDataPath("logins.txt"));
    OperationLog log(resolveDataPath("logs.txt"));

    while (true) {
        std::cout << "\n===== 学生成绩管理系统 =====\n";
        std::cout << "1. 学生登录  2. 教师登录  3. 管理员登录  0. 退出\n";
        std::string choice = readLine("请选择：");

        Role expected = Role::Unknown;
        if (choice == "1") expected = Role::Student;
        else if (choice == "2") expected = Role::Teacher;
        else if (choice == "3") expected = Role::Admin;
        else if (choice == "0") break;
        else if (choice.empty()) { std::cout << "请输入有效选项。\n"; continue; }
        else { std::cout << "输入无效。\n"; continue; }

        std::string prompt = expected == Role::Teacher ? "请输入工号："
                           : expected == Role::Admin   ? "请输入管理员编号："
                                                      : "请输入学号：";
        std::string id = readLine(prompt);
        std::string pwd = readLine("请输入密码：");
        if (id.empty()) { std::cout << "账号不能为空。\n"; continue; }
        if (tooLong(id)) { std::cout << "账号过长（最多 32 位）。\n"; continue; }
        if (pwd.empty()) { std::cout << "密码不能为空。\n"; continue; }

        LoginResult r = auth.login(id, pwd, expected);
        if (!r.ok) {
            std::cout << "登录失败：" << r.message << "\n";
            continue;
        }
        log.addlog(r.user.id, roleToChinese(r.user.role), "登录系统");
        std::cout << "欢迎，" << r.user.name << "（" << roleToChinese(r.user.role) << "）\n";

        switch (r.user.role) {
            case Role::Teacher:
                teacherMenu(r.user, students, courses, scores, auth, log);
                break;
            case Role::Student:
                studentMenu(r.user, students, courses, scores, auth, log);
                break;
            case Role::Admin:
                adminMenu(r.user, users, log);
                break;
            default:
                break;
        }
    }
    return 0;
}
