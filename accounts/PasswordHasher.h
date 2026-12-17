#pragma once

#include <string>

namespace sms {

class PasswordHasher {
public:
    static std::string makeSalt();
    // 新账号保存带算法版本的 PBKDF2 哈希。
    static std::string hash(const std::string& password, const std::string& salt);
    static bool verify(const std::string& password,
                       const std::string& salt,
                       const std::string& expectedHash);
};

std::string sha256Hex(const std::string& input);

}  // namespace sms
