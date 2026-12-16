#pragma once

#include <string>

namespace sms {

// 读取整个输入。失败时保留原输出值。
bool parseIntInRange(const std::string& text, int minimum, int maximum, int& value);
bool parseNonNegativeNumber(const std::string& text, double& value);

}  // namespace sms
