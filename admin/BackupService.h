#pragma once

#include <string>

namespace sms {

// 在数据目录的 backups 文件夹下创建或恢复一个命名快照。
bool createDataBackup(const std::string& dataDirectory,
                      const std::string& name, std::string& error);
bool restoreDataBackup(const std::string& dataDirectory,
                       const std::string& name, std::string& error);

}  // namespace sms
