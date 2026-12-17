#pragma once
// 密码存储接口：对外只暴露「造盐 / 算哈希 / 校验」。
// 自定义需求 1（密码加密存储）由组员负责，届时替换本文件实现即可，
// 调用方（UserRepository、AuthService）不需要改动。
#include <string>

namespace sms {

class PasswordHasher {
public:
    // 生成 16 字节随机盐，返回 32 位十六进制字符串
    static std::string makeSalt();

    // SHA-256(salt + 明文密码)，返回 64 位十六进制字符串
    static std::string hash(const std::string& password, const std::string& salt);

    // 校验：重新算一遍比对（常数时间比较，避免时序侧信道）
    static bool verify(const std::string& password,
                       const std::string& salt,
                       const std::string& expectedHash);
};

// 内部使用，单元测试也会用到
std::string sha256Hex(const std::string& input);

}  // namespace sms
