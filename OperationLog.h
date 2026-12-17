#pragma once
// 操作日志：data/logs.txt
// 格式：时间|账号|角色|操作|详情（字段内不允许出现 | 和换行，写入时自动替换）
#include <string>
#include <vector>

namespace sms {

struct LogEntry {
    std::string time;
    std::string userId;
    std::string role;
    std::string action;
    std::string detail;
};

class OperationLog {
public:
    explicit OperationLog(std::string path);

    // append 为 const：日志按追加方式写文件，不改变对象状态
    void append(const std::string& userId, const std::string& role,
                const std::string& action, const std::string& detail) const;

    std::vector<LogEntry> all() const;
    const std::string& path() const { return path_; }

private:
    std::string path_;
};

}  // namespace sms
