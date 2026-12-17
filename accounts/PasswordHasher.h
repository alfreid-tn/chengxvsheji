#pragma once

#include <string>

namespace sms {

// 密码处理：只存加盐哈希，不存明文。
class PasswordHasher {
public:
    // 生成一段随机盐（64 个十六进制字符）。
    static std::string makeSalt();
    // 把盐和密码一起哈希，返回带格式前缀的哈希字符串。
    static std::string hash(const std::string& password, const std::string& salt);
    // 登录或改密时，用同样的盐重新计算再比较。
    static bool verify(const std::string& password,
                       const std::string& salt,
                       const std::string& expectedHash);
};

}  // namespace sms