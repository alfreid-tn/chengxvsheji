#pragma once

#include <string>
#include <vector>

namespace sms {

class ClassRepository {
public:
    explicit ClassRepository(std::string path);
    bool load();
    std::vector<std::string> classesOfTeacher(const std::string& teacherId) const;

private:
    struct Binding { std::string classId; std::string teacherId; };
    std::string path_;
    std::vector<Binding> bindings_;
};

}  // namespace sms
