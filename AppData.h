#pragma once

#include <filesystem>

namespace sms {

bool prepareDataDirectory(const std::filesystem::path& directory);
bool seedDemoData(const std::filesystem::path& directory);
bool initAdministrator(const std::filesystem::path& directory);

}  // namespace sms
