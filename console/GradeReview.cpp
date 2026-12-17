#include "GradeReview.h"

#include "Common.h"
#include "MenuCommon.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

namespace sms {
namespace {

// 状态只有两种，不做更多分类。
const string Pending = "待处理";
const string Done = "已处理";

// 字段里的竖线和换行会破坏文件格式，统一替换成空格。
string clean(string text) {
    for (char& ch : text) {
        if (ch == '|' || ch == '\r' || ch == '\n') ch = ' ';
    }
    return text;
}

// 读出全部行，文件还没创建时拿到空表。
vector<string> loadRows(const string& path) {
    vector<string> rows;
    ifstream file(path);
    if (!file) return rows;

    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) rows.push_back(line);
    }
    return rows;
}

// 整份重写；writeTextFile 先写临时文件再替换，失败时不会留下半截文件。
bool saveRows(const string& path, const vector<string>& rows) {
    string text;
    for (const string& row : rows) text += row + '\n';
    return writeTextFile(path, text);
}

// 打印一条申请。一行固定切成 6 个字段：
// 编号|学号|课程编号|申请原因|状态|处理回复
void printRow(const SchoolData& data, const vector<string>& f) {
    cout << "\n编号：" << f[0] << "  学号：" << f[1]
         << "  课程：" << data.courses.label(f[2]) << '\n'
         << "状态：" << f[4] << "  申请原因：" << f[3] << '\n';
    if (!f[5].empty()) cout << "处理回复：" << f[5] << '\n';
}

// 学生提交申请。
void submitReview(SchoolData& data, const User& actor, const string& path) {
    const string courseId = readLine("课程编号（回车返回）：");
    if (courseId.empty()) return;

    // 成绩必须真实存在，防止随便填一个编号。
    if (!data.grades.find(actor.id, courseId)) {
        cout << "没有找到你在该课程的成绩。\n";
        return;
    }

    vector<string> rows = loadRows(path);

    // 同一门课已有待处理申请时不允许重复提交。
    for (const string& row : rows) {
        const vector<string> f = splitFields(row);
        if (f.size() >= 6 && f[1] == actor.id && f[2] == courseId
            && f[4] == Pending) {
            cout << "该课程已有待处理申请，编号：" << f[0] << "。\n";
            return;
        }
    }

    const string reason = readLine("申请原因：");
    if (reason.empty()) {
        cout << "原因不能为空。\n";
        return;
    }

    const string number = to_string(rows.size() + 1);
    rows.push_back(number + "|" + actor.id + "|" + clean(courseId) + "|"
                   + clean(reason) + "|" + Pending + "|");

    if (saveRows(path, rows)) {
        cout << "提交成功，申请编号：" << number << "。\n";
        data.log.addlog(actor.id, "学生", "提交成绩复核", "课程 " + courseId);
    } else {
        cout << "保存失败，请返回重试。\n";
    }
}

// 学生只看自己的申请。
void listMine(const SchoolData& data, const User& actor, const string& path) {
    bool found = false;
    for (const string& row : loadRows(path)) {
        const vector<string> f = splitFields(row);
        if (f.size() >= 6 && f[1] == actor.id) {
            printRow(data, f);
            found = true;
        }
    }
    if (!found) cout << "你还没有提交过复核申请。\n";
    data.log.addlog(actor.id, "学生", "查看本人复核", "成功");
}

// 教师和管理员看全部申请。
void listAll(const SchoolData& data, const User& actor, const string& path) {
    const vector<string> rows = loadRows(path);
    if (rows.empty()) {
        cout << "暂无复核申请。\n";
        return;
    }
    for (const string& row : rows) {
        const vector<string> f = splitFields(row);
        if (f.size() >= 6) printRow(data, f);
    }
    data.log.addlog(actor.id, roleToChinese(actor.role), "查看全部复核", "成功");
}

// 教师和管理员处理申请：填上回复，状态改成已处理。
void handleReview(SchoolData& data, const User& actor, const string& path) {
    const string number = readLine("要处理的申请编号（回车返回）：");
    if (number.empty()) return;

    vector<string> rows = loadRows(path);
    for (string& row : rows) {
        vector<string> f = splitFields(row);
        if (f.size() < 6 || f[0] != number) continue;

        if (f[4] != Pending) {
            cout << "该申请已经处理过了。\n";
            return;
        }

        const string reply = readLine("处理回复（如：维持原分 / 已更正为 85）：");
        if (reply.empty()) {
            cout << "回复不能为空。\n";
            return;
        }

        f[4] = Done;
        f[5] = clean(reply);
        row = f[0] + "|" + f[1] + "|" + f[2] + "|" + f[3] + "|"
              + f[4] + "|" + f[5];

        if (saveRows(path, rows)) {
            cout << "已处理，编号：" << number << "。如需改分，请用成绩修改功能。\n";
            data.log.addlog(actor.id, roleToChinese(actor.role),
                            "处理成绩复核", "申请 " + number);
        } else {
            cout << "保存失败，请返回重试。\n";
        }
        return;
    }
    cout << "没有找到该编号的申请。\n";
}

}  // namespace

// 入口签名与原来完全一致，三个角色菜单不用改。
void runGradeReviewMenu(SchoolData& data, const User& actor) {
    const string path = (data.directory / "grade_reviews.txt").string();

    while (true) {
        if (actor.role == Role::Student) {
            cout << "\n===== 成绩复核 =====\n"
                 << "1.提交复核申请  2.查看我的申请  0.返回\n";
            const int choice = askChoice(2);
            if (choice == 0) return;
            if (choice == 1) submitReview(data, actor, path);
            else if (choice == 2) listMine(data, actor, path);
            else cout << "请输入菜单中的选项。\n";
        } else {
            cout << "\n===== 成绩复核处理 =====\n"
                 << "1.查看全部申请  2.处理申请  0.返回\n";
            const int choice = askChoice(2);
            if (choice == 0) return;
            if (choice == 1) listAll(data, actor, path);
            else if (choice == 2) handleReview(data, actor, path);
            else cout << "请输入菜单中的选项。\n";
        }
    }
}

}  // namespace sms
