#include "ClassInfo.h"

#include "Common.h"

#include <fstream>
#include <algorithm>

namespace sms {

ClassRepository::ClassRepository(std::string path) : path_(std::move(path)) {}

bool ClassRepository::load() {
    bindings_.clear();
    std::ifstream in(path_);
    if (!in) return true;  // 没有对照表时，不给任何教师分配班级。

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto pos = line.find('|');
        if (pos == std::string::npos) continue;
        const std::string cls = trim(line.substr(0, pos));
        const std::string tid = trim(line.substr(pos + 1));
        if (cls.empty() || tid.empty()) continue;
        bindings_.push_back({cls, tid});
    }
    return true;
}

std::vector<std::string> ClassRepository::classesOfTeacher(
    const std::string& teacherId) const {
    std::vector<std::string> out;
    for (const auto& b : bindings_) {
        if (b.teacherId == teacherId &&
            std::find(out.begin(), out.end(), b.classId) == out.end()) {
            out.push_back(b.classId);
        }
    }
    return out;
}

}  // namespace sms
