#include "Common.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <filesystem>
#include <ctime>
#include <fstream>
#include <sys/stat.h>

namespace sms {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::cout.flush();
    std::string line;
    if (!std::getline(std::cin, line)) return "";
    return trim(line);
}

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto first = s.find_first_not_of(ws);
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields(1);
    for (char ch : line) {
        if (ch == '|') fields.push_back("");
        else fields.back() += ch;
    }
    return fields;
}

bool writeTextFile(const std::string& path, const std::string& text) {
    namespace fs = std::filesystem;
    const fs::path stage = path + ".writing";
    std::error_code error;
    if (!fs::create_directory(stage, error)) return false;

    const auto temporary = stage / "content";
    std::ofstream output(temporary, std::ios::binary);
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

std::string nowTimestamp() {
    const std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
    return buf;
}

std::string nowStamp() {
    const std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &local);
    return buf;
}

std::string resolveExportRoot() {
    struct stat st;
    if (stat("exports", &st) == 0 && (st.st_mode & S_IFDIR)) return "exports";
    if (stat("../exports", &st) == 0 && (st.st_mode & S_IFDIR)) return "../exports";
    return "exports";
}

std::string resolveDataPath(const std::string& filename) {
    const std::string direct = "data/" + filename;
    std::ifstream probe(direct);
    if (probe) return direct;
    const std::string upper = "../data/" + filename;
    std::ifstream probe2(upper);
    if (probe2) return upper;
    return direct;  // 都不存在时回落到 data/，交给调用方创建
}

}  // namespace sms
