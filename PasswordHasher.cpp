#include "PasswordHasher.h"

#include <climits>
#include <stdexcept>

#if defined(__APPLE__)
#include <CommonCrypto/CommonCryptoError.h>
#include <CommonCrypto/CommonDigest.h>
#include <CommonCrypto/CommonKeyDerivation.h>
#include <cstdlib>
#elif defined(_WIN32)
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif

using namespace std;

namespace sms {
namespace {

const int SaltSize = 16;
const int DigestSize = 32;
const int Rounds = 600000;
const string Version = "pbkdf2-sha256$" + to_string(Rounds) + "$";
const string HexDigits = "0123456789abcdef";

void fillRandomSalt(unsigned char salt[]);
string toHex(const unsigned char bytes[], int size);
bool readSalt(const string& text, unsigned char salt[]);
string derivePasswordHex(const string& password, unsigned char salt[]);
bool sameHash(const string& first, const string& second);

}  // namespace

// 第一步：生成随机盐，再转换成方便写入账号文件的字符。
string PasswordHasher::makeSalt() {
    unsigned char salt[SaltSize] = {0};
    fillRandomSalt(salt);
    return toHex(salt, SaltSize);
}

// 第二步：读取盐，让系统密码库计算哈希，前面带上算法版本。
string PasswordHasher::hash(const string& password, const string& salt) {
    unsigned char saltBytes[SaltSize] = {0};
    if (!readSalt(salt, saltBytes)) {
        throw invalid_argument("密码盐格式不正确。");
    }
    return Version + derivePasswordHex(password, saltBytes);
}

// 第三步：登录时用同一份盐重新计算，再与保存的哈希比较。
bool PasswordHasher::verify(const string& password, const string& salt,
                            const string& expectedHash) {
    try {
        const bool usesNewFormat = expectedHash.find(Version) == 0;
        if (usesNewFormat) {
            return sameHash(hash(password, salt), expectedHash);
        }

        // 小组旧格式只保存 SHA-256 的十六进制结果。
        if (expectedHash.size() == DigestSize * 2) {
            unsigned char saltBytes[SaltSize] = {0};
            if (!readSalt(salt, saltBytes)) return false;
            return sameHash(sha256Hex(salt + password), expectedHash);
        }
    } catch (const exception&) {
        return false;
    }
    return false;
}

namespace {

string toHex(const unsigned char bytes[], int size) {
    string text;
    for (int i = 0; i < size; ++i) {
        text += HexDigits[bytes[i] / 16];
        text += HexDigits[bytes[i] % 16];
    }
    return text;
}

bool readSalt(const string& text, unsigned char salt[]) {
    if (text.size() != SaltSize * 2) return false;
    for (int i = 0; i < SaltSize; ++i) {
        const size_t high = HexDigits.find(text[i * 2]);
        const size_t low = HexDigits.find(text[i * 2 + 1]);
        if (high == string::npos || low == string::npos) return false;
        salt[i] = static_cast<unsigned char>(high * 16 + low);
    }
    return true;
}

bool sameHash(const string& first, const string& second) {
    if (first.size() != second.size()) return false;
    // 比较每一个字符，直到循环结束才判断是否相同。
    volatile unsigned char difference = 0;
    for (size_t i = 0; i < first.size(); ++i) {
        difference = static_cast<unsigned char>(difference | (first[i] ^ second[i]));
    }
    return difference == 0;
}

// 以下函数调用不同操作系统的密码库。
void fillRandomSalt(unsigned char salt[]) {
#if defined(__APPLE__)
    arc4random_buf(salt, SaltSize);
#elif defined(_WIN32)
    if (BCryptGenRandom(nullptr, salt, SaltSize, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        throw runtime_error("无法生成随机盐。");
    }
#else
    if (RAND_bytes(salt, SaltSize) != 1) {
        throw runtime_error("无法生成随机盐。");
    }
#endif
}

string derivePasswordHex(const string& password, unsigned char salt[]) {
    if (password.size() > INT_MAX) throw invalid_argument("密码过长。");
    unsigned char digest[DigestSize] = {0};
#if defined(__APPLE__)
    const bool ok = CCKeyDerivationPBKDF(kCCPBKDF2, password.data(), password.size(),
                                         salt, SaltSize, kCCPRFHmacAlgSHA256,
                                         Rounds, digest, DigestSize) == kCCSuccess;
#elif defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                    nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) {
        throw runtime_error("无法打开系统密码哈希库。");
    }
    const bool ok = BCryptDeriveKeyPBKDF2(algorithm,
        reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
        static_cast<ULONG>(password.size()), salt, SaltSize, Rounds,
        digest, DigestSize, 0) == 0;
    BCryptCloseAlgorithmProvider(algorithm, 0);
#else
    const bool ok = PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                                      salt, SaltSize, Rounds, EVP_sha256(),
                                      DigestSize, digest) == 1;
#endif
    if (!ok) throw runtime_error("无法计算密码哈希。");
    return toHex(digest, DigestSize);
}

}  // namespace

// 备份模块也用它计算文件校验值。
string sha256Hex(const string& input) {
    if (input.size() > UINT_MAX) throw invalid_argument("文件过大，无法校验。");
    unsigned char digest[DigestSize] = {0};
#if defined(__APPLE__)
    const bool ok = CC_SHA256(input.data(), static_cast<CC_LONG>(input.size()), digest)
                    != nullptr;
#elif defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
        throw runtime_error("无法打开系统 SHA-256 库。");
    }
    const bool ok = BCryptHash(algorithm, nullptr, 0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(input.data())),
        static_cast<ULONG>(input.size()), digest, DigestSize) == 0;
    BCryptCloseAlgorithmProvider(algorithm, 0);
#else
    const bool ok = EVP_Digest(input.data(), input.size(), digest,
                               nullptr, EVP_sha256(), nullptr) == 1;
#endif
    if (!ok) throw runtime_error("无法计算文件校验值。");
    return toHex(digest, DigestSize);
}

}  // namespace sms
