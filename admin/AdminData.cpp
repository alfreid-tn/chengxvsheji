#include "AdminData.h"
#include "InputValidation.h"
#include "LogService.h"
#include "Student.h"
#include "User.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;

namespace sms {
namespace {

enum Kind { Students, Classes, Courses, Scores };

struct Table {
    string title;
    string filename;
    vector<string> fields;
    size_t keySize;
    vector<vector<string>> rows;
    vector<string> comments;
};

string trim(const string& text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    return text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
}

vector<string> split(const string& line) {
    vector<string> fields(1);
    for (char ch : line) {
        if (ch == '|') fields.push_back("");
        else fields.back() += ch;
    }
    return fields;
}

void writeRow(ostream& output, const vector<string>& row) {
    for (size_t i = 0; i < row.size(); ++i) {
        if (i > 0) output << '|';
        output << row[i];
    }
    output << '\n';
}

size_t findRow(const Table& table, const vector<string>& key) {
    for (size_t i = 0; i < table.rows.size(); ++i) {
        size_t column = 0;
        while (column < key.size() && key[column] == table.rows[i][column]) {
            ++column;
        }
        if (column == key.size()) return i;
    }
    return table.rows.size();
}

bool loadTable(Table& table, Kind kind, const filesystem::path& directory,
               ostream& output) {
    const auto path = directory / table.filename;
    error_code fileError;
    const bool exists = filesystem::exists(path, fileError);
    if (!fileError && !exists) return true;

    ifstream file(path);
    if (!file) {
        output << "无法读取 " << table.filename << '\n';
        return false;
    }

    string line;
    size_t lineNumber = 0;
    while (getline(file, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        if (line[0] == '#') {
            table.comments.push_back(line);
            continue;
        }

        vector<string> row = split(line);
        if (row.size() != table.fields.size()) {
            output << table.filename << " 第 " << lineNumber << " 行格式有误。\n";
            return false;
        }

        vector<string> key;
        for (size_t i = 0; i < table.keySize; ++i) {
            if (trim(row[i]).empty()) {
                output << table.filename << " 第 " << lineNumber << " 行格式有误。\n";
                return false;
            }
            key.push_back(row[i]);
        }
        const size_t found = findRow(table, key);
        if (found == table.rows.size()) {
            table.rows.push_back(row);
        } else if (kind == Classes) {
            // 组员的班级文件允许同一班级对应多名教师，每个绑定单独一行。
            if (!row[1].empty()) {
                string& teachers = table.rows[found][1];
                if (!teachers.empty()) teachers += '|';
                teachers += row[1];
            }
        } else {
            output << table.filename << " 第 " << lineNumber << " 行的编号重复。\n";
            return false;
        }
    }
    if (!file.eof()) {
        output << "读取 " << table.filename << " 时发生错误。\n";
        return false;
    }
    return true;
}

bool saveTable(const Table& table, Kind kind, const vector<vector<string>>& rows,
               const filesystem::path& directory) {
    const auto path = directory / table.filename;
    const auto temporary = directory / (table.filename + ".tmp");
    ofstream file(temporary);
    if (!file) return false;

    for (const string& comment : table.comments) file << comment << '\n';
    for (const vector<string>& row : rows) {
        if (kind == Classes) {
            for (const string& teacher : split(row[1])) {
                writeRow(file, {row[0], teacher});
            }
        } else {
            writeRow(file, row);
        }
    }
    file.close();

    // 临时文件写完后再替换正式文件，失败时清理临时文件。
    error_code fileError;
    if (file) {
        filesystem::rename(temporary, path, fileError);
        if (!fileError) return true;
    }
    filesystem::remove(temporary, fileError);
    return false;
}

bool readField(istream& input, ostream& output, const string& label, string& value) {
    output << label << "：";
    if (!getline(input, value)) return false;
    value = trim(value);
    return true;
}

bool readFields(istream& input, ostream& output, const Table& table,
                size_t lastField, vector<string>& row) {
    for (size_t i = row.size(); i < lastField; ++i) {
        string value;
        if (!readField(input, output, table.fields[i], value)) return false;
        row.push_back(value);
    }
    return true;
}

string validateRow(Kind kind, const vector<string>& row, const vector<Table>& tables) {
    if (kind == Students) {
        const Student student{row[0], row[1], row[2], row[3], row[4], row[5]};
        string error;
        if (!validateStudent(student, error)) return error;
        if (findRow(tables[Classes], {student.classId}) == tables[Classes].rows.size()) {
            return "班级不存在，请先新增班级。";
        }
        return "";
    }

    for (size_t i = 0; i < row.size(); ++i) {
        // 班级可暂未分配教师。多个工号用 | 隔开，保存时分行写出。
        if (kind == Classes && i == 1) continue;
        if (row[i].empty() || row[i].find('|') != string::npos) {
            return "请输入非空字段，字段里不能包含竖线 |。";
        }
    }

    if (kind == Classes) {
        if (!row[1].empty()) {
            for (const string& teacher : split(row[1])) {
                if (teacher.empty() || trim(teacher) != teacher) {
                    return "请用 | 分隔多个教师工号，两侧不用加空格。";
                }
            }
        }
    } else if (kind == Courses) {
        double credit;
        if (!parseNonNegativeNumber(row[2], credit)) return "学分请输入非负数。";
    } else {
        if (findRow(tables[Students], {row[0]}) == tables[Students].rows.size()) {
            return "学号不存在，请先新增学生。";
        }
        if (findRow(tables[Courses], {row[1]}) == tables[Courses].rows.size()) {
            return "课程编号不存在，请先新增课程。";
        }
        int score;
        if (!parseIntInRange(row[2], 0, 100, score)) return "成绩请输入 0 到 100 的整数。";
    }
    return "";
}

// 控制台和桌面版都用这一步检查并写入新增档案。
string saveNewStudent(const vector<string>& row, vector<Table>& tables,
                      const filesystem::path& directory) {
    Table& students = tables[Students];
    if (findRow(students, {row[0]}) != students.rows.size()) {
        return "该学号已存在。";
    }

    const string error = validateRow(Students, row, tables);
    if (!error.empty()) return error;

    auto updated = students.rows;
    updated.push_back(row);
    if (!saveTable(students, Students, updated, directory)) {
        return "保存失败，原记录保留。";
    }
    students.rows.swap(updated);
    return "";
}

string deletionError(Kind kind, const string& id, const vector<Table>& tables) {
    if (kind == Classes) {
        for (const vector<string>& student : tables[Students].rows) {
            if (student[4] == id) return "该班仍有学生。请先转班或处理学生档案。";
        }
    } else if (kind == Students || kind == Courses) {
        const size_t column = kind == Students ? 0 : 1;
        for (const vector<string>& grade : tables[Scores].rows) {
            if (grade[column] == id) return "该记录仍关联成绩。请先处理相关成绩。";
        }
    }
    return "";
}

void showRows(const Table& table, ostream& output, size_t first, size_t last) {
    if (first == last) {
        output << "暂无记录。\n";
        return;
    }
    writeRow(output, table.fields);
    for (size_t i = first; i < last; ++i) writeRow(output, table.rows[i]);
}

void maintainTable(Kind kind, vector<Table>& tables, const filesystem::path& directory,
                   istream& input, ostream& output,
                   const LogService* audit, const string& adminId) {
    Table& table = tables[kind];
    const auto record = [&](const string& action, const string& result) {
        if (audit && !audit->log(adminId, Role::Admin, table.title + " " + action, result)) {
            output << "操作日志写入失败。\n";
        }
    };
    const vector<string> actions = {"新增", "查询", "修改", "删除"};
    string action;
    while (true) {
        output << "\n" << table.title
               << "  1.新增  2.按编号查询  3.修改  4.删除  5.列出全部  0.返回\n";
        if (!readField(input, output, "请选择", action) || action == "0") return;
        if (action == "5") {
            showRows(table, output, 0, table.rows.size());
            record("列出全部", "成功");
            continue;
        }
        if (action != "1" && action != "2" && action != "3" && action != "4") {
            output << "请输入菜单中的选项。\n";
            continue;
        }

        vector<string> key;
        if (!readFields(input, output, table, table.keySize, key)) return;
        string description = actions[action[0] - '1'];
        for (const string& id : key) description += " " + id;
        const size_t index = findRow(table, key);
        const bool exists = index < table.rows.size();
        if (action == "1" && exists) {
            output << "编号已存在，请使用修改。\n";
            record(description, "失败：编号已存在");
            continue;
        }
        if (action != "1" && !exists) {
            output << "没有找到该记录。\n";
            record(description, "失败：记录不存在");
            continue;
        }
        if (action == "2") {
            showRows(table, output, index, index + 1);
            record(description, "成功");
            continue;
        }

        vector<vector<string>> changed = table.rows;
        if (action == "4") {
            const string reason = deletionError(kind, key[0], tables);
            if (!reason.empty()) {
                output << reason << '\n';
                record(description, "失败：" + reason);
                continue;
            }
            changed.erase(changed.begin() + index);
        } else {
            // 新增和修改共用录入与校验。修改时保留原编号。
            vector<string> row = key;
            if (!readFields(input, output, table, table.fields.size(), row)) return;
            if (kind == Students && action == "1") {
                const string error = saveNewStudent(row, tables, directory);
                output << (error.empty() ? "操作成功，已保存。" : error) << '\n';
                record(description, error.empty() ? "成功" : "失败：" + error);
                continue;
            }
            const string error = validateRow(kind, row, tables);
            if (!error.empty()) {
                output << error << '\n';
                record(description, "失败：" + error);
                continue;
            }
            if (exists) changed[index] = row;
            else changed.push_back(row);
            if (kind == Scores) {
                if (exists) description += " 原分 " + table.rows[index][2];
                description += " 新分 " + row[2];
            }
        }

        // 先保存文件，成功后才更新内存中的记录。
        if (!saveTable(table, kind, changed, directory)) {
            output << "保存失败，原记录保留。\n";
            record(description, "失败：保存失败");
            continue;
        }
        table.rows.swap(changed);
        output << "操作成功，已保存。\n";
        record(description, "成功");
    }
}

vector<Table> dataTables() {
    return {
        {"学生资料", "students.txt", {"学号", "姓名", "性别", "年级", "班级编号", "联系方式"}, 1, {}, {}},
        {"班级", "classes.txt", {"班级编号", "教师工号（可留空，多个用 | 分隔）"}, 1, {}, {}},
        {"科目", "courses.txt", {"课程编号", "课程名称", "学分"}, 1, {}, {}},
        {"成绩", "scores.txt", {"学号", "课程编号", "成绩"}, 2, {}, {}},
    };
}

}  // namespace

bool addStudentRecord(const string& dataDirectory, const User& actor,
                      const Student& student, string& error) {
    if (actor.role != Role::Admin || !actor.active || actor.id.empty()) {
        error = "只有管理员可以添加学生档案。";
        return false;
    }
    const filesystem::path directory(dataDirectory);
    auto tables = dataTables();
    auto& students = tables[Students];
    ostringstream details;
    if (!loadTable(students, Students, directory, details) ||
        !loadTable(tables[Classes], Classes, directory, details)) {
        error = trim(details.str());
        return false;
    }

    const vector<string> row{student.id, student.name, student.gender,
                             student.grade, student.classId, student.phone};
    error = saveNewStudent(row, tables, directory);
    if (!error.empty()) return false;

    LogService audit((directory / "logs.txt").string());
    audit.log(actor.id, actor.role, "学生资料 新增 " + student.id, "成功");
    return true;
}

bool runAdminDataMenu(const string& dataDirectory, istream& input, ostream& output,
                      const LogService* audit, const string& adminId) {
    const filesystem::path directory(dataDirectory);
    error_code fileError;
    filesystem::create_directories(directory, fileError);
    if (fileError) {
        output << "无法打开数据目录。\n";
        return false;
    }

    auto tables = dataTables();
    for (size_t i = 0; i < tables.size(); ++i) {
        if (!loadTable(tables[i], static_cast<Kind>(i), directory, output)) return false;
    }

    string choice;
    while (true) {
        output << "\n管理员数据维护\n1.学生资料  2.班级  3.科目  4.成绩  0.退出\n";
        if (!readField(input, output, "请选择", choice) || choice == "0") return true;
        if (choice.size() != 1 || choice[0] < '1' || choice[0] > '4') {
            output << "请输入菜单中的选项。\n";
            continue;
        }
        const auto kind = static_cast<Kind>(choice[0] - '1');
        maintainTable(kind, tables, directory, input, output, audit, adminId);
        if (!input) return true;
    }
}

}  // namespace sms
