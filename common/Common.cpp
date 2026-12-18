#include "Common.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <climits>
#include <cmath>
#include <filesystem>
#include <ctime>
#include <fstream>
#include <sys/stat.h>

using namespace std;

namespace sms {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

string readLine(const string& prompt) {
    cout << prompt;
    cout.flush();
    string line;
    if (!getline(cin, line)) return "";
    return trim(line);
}

int askChoice(int maxChoice) {
    const string text = readLine("请选择: ");
    if (!cin) return 0;
    int choice;
    return parseIntInRange(text, 0, maxChoice, choice) ? choice : -1;
}

// 账号可含中文或标点，转成固定安全字符后再用作目录名。
string fileKey(const string& id) {
    const string digits = "0123456789abcdef";
    string result;
    for (unsigned char ch : id) {
        result += digits[ch / 16];
        result += digits[ch % 16];
    }
    return result;
}

string trim(const string& s) {
    const char* ws = " \t\r\n";
    const auto first = s.find_first_not_of(ws);
    if (first == string::npos) return "";
    const auto last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

vector<string> splitFields(const string& line) {
    vector<string> fields(1);
    for (char ch : line) {
        if (ch == '|') fields.push_back("");
        else fields.back() += ch;
    }
    return fields;
}

bool parseIntInRange(const string& text, int minimum, int maximum, int& value) {
    size_t first = text.find_first_not_of(" \t\r\n\f\v");
    if (first == string::npos) return false;
    const size_t last = text.find_last_not_of(" \t\r\n");

    // 跳过开头的正负号，后面至少要有一位数字。
    const bool negative = text[first] == '-';
    if (negative || text[first] == '+') ++first;
    if (first > last) return false;

    // 先按正数累加，最后再加符号。int 的最小值取绝对值要用更大的类型。
    long long limit = INT_MAX;
    if (negative) limit = -(long long)INT_MIN;

    long long number = 0;
    for (size_t i = first; i <= last; ++i) {
        const char ch = text[i];
        if (ch < '0' || ch > '9') return false;
        const int digit = ch - '0';

        // 先检查下一步是否超出范围，再乘 10、加上这一位。
        if (number > (limit - digit) / 10) return false;
        number = number * 10 + digit;
    }

    if (negative) number = -number;
    if (number < minimum || number > maximum) return false;

    value = (int)number;
    return true;
}

bool parseNonNegativeNumber(const string& text, double& value) {
    try {
        size_t end = 0;
        const double number = stod(text, &end);
        if (text.find_first_not_of(" \t\r\n", end) != string::npos
            || !isfinite(number) || number < 0) return false;
        value = number;
        return true;
    } catch (...) {
        return false;
    }
}

bool sameFile(const string& first, const string& second) {
    error_code error;
    if (filesystem::equivalent(first, second, error)) return true;
    return filesystem::path(first).lexically_normal()
           == filesystem::path(second).lexically_normal();
}

bool writeTextFile(const string& path, const string& text) {
    namespace fs = filesystem;
    const fs::path stage = path + ".writing";
    error_code error;
    if (!fs::create_directory(stage, error)) return false;

    const auto temporary = stage / "content";
    ofstream output(temporary, ios::binary);
    output << text;
    output.close();
    bool saved = false;
    if (output) {
        fs::rename(temporary, path, error);
        saved = !error;
    }
    fs::remove_all(stage, error);
    return saved;
}

string nowTimestamp() {
    const time_t t = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
    return buf;
}

string nowStamp() {
    const time_t t = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[32];
    strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &local);
    return buf;
}

string resolveExportRoot() {
    struct stat st;
    if (stat("exports", &st) == 0 && (st.st_mode & S_IFDIR)) return "exports";
    if (stat("../exports", &st) == 0 && (st.st_mode & S_IFDIR)) return "../exports";
    return "exports";
}

string resolveDataPath(const string& filename) {
    const string direct = "data/" + filename;
    ifstream probe(direct);
    if (probe) return direct;
    const string upper = "../data/" + filename;
    ifstream probe2(upper);
    if (probe2) return upper;
    return direct;  // 都不存在时回落到 data/，交给调用方创建
}

}  // namespace sms
