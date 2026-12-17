#include "PasswordHasher.h"

#include <functional>
#include <random>

using namespace std;

namespace sms {
namespace {

const string HexDigits = "0123456789abcdef";

// 把 size_t 数值转成 16 位十六进制字符串。
string toHex(size_t value) {
    string text;
    for (int i = 15; i >= 0; --i) {
        text += HexDigits[(value >> (i * 4)) & 0xF];
    }
    return text;
}

}  // namespace

// 第一步：生成随机盐，4 组随机数拼成 64 个十六进制字符。
string PasswordHasher::makeSalt() {
    random_device rd;
    string salt;
    for (int i = 0; i < 4; ++i) salt += toHex(rd());
    return salt;
}

// 第二步：把盐和密码拼起来，用标准库哈希，再加格式前缀。
string PasswordHasher::hash(const string& password, const string& salt) {
    // 写 std::hash 而不是 hash：类里也有一个叫 hash 的函数，会遮住标准库的名字。
    return "simple-hash$" + toHex(std::hash<string>{}(salt + password));
}

// 第三步：登录时用同样的盐和输入密码重新算一遍，和保存的哈希比较。
bool PasswordHasher::verify(const string& password, const string& salt,
                            const string& expectedHash) {
    return hash(password, salt) == expectedHash;
}

}  // namespace sms