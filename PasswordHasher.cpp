#include "PasswordHasher.h"

#include <array>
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

constexpr size_t SaltSize = 16;
constexpr size_t DigestSize = 32;
constexpr int Rounds = 600000;
const string Version = "pbkdf2-sha256$" + to_string(Rounds) + "$";

string toHex(const unsigned char* bytes, size_t size) {
    const string digits = "0123456789abcdef";
    string hex;
    for (size_t i = 0; i < size; ++i) {
        hex += digits[bytes[i] / 16];
        hex += digits[bytes[i] % 16];
    }
    return hex;
}

bool readSalt(const string& hex, array<unsigned char, SaltSize>& salt) {
    if (hex.size() != SaltSize * 2) return false;
    const string digits = "0123456789abcdef";
    for (size_t i = 0; i < salt.size(); ++i) {
        const size_t high = digits.find(hex[i * 2]);
        const size_t low = digits.find(hex[i * 2 + 1]);
        if (high == string::npos || low == string::npos) return false;
        salt[i] = static_cast<unsigned char>(high * 16 + low);
    }
    return true;
}

bool sameHash(const string& a, const string& b) {
    if (a.size() != b.size()) return false;
    volatile unsigned char difference = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        difference = static_cast<unsigned char>(difference | (a[i] ^ b[i]));
    }
    return difference == 0;
}

}  // namespace

string PasswordHasher::makeSalt() {
    array<unsigned char, SaltSize> salt{};
#if defined(__APPLE__)
    arc4random_buf(salt.data(), salt.size());
#elif defined(_WIN32)
    if (BCryptGenRandom(nullptr, salt.data(), static_cast<ULONG>(salt.size()),
                        BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        throw runtime_error("无法生成随机盐。");
    }
#else
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) {
        throw runtime_error("无法生成随机盐。");
    }
#endif
    return toHex(salt.data(), salt.size());
}

string PasswordHasher::hash(const string& password, const string& saltText) {
    array<unsigned char, SaltSize> salt{};
    if (!readSalt(saltText, salt)) throw invalid_argument("密码盐格式不正确。");
    if (password.size() > INT_MAX) throw invalid_argument("密码过长。");

    array<unsigned char, DigestSize> digest{};
#if defined(__APPLE__)
    const bool ok = CCKeyDerivationPBKDF(kCCPBKDF2, password.data(), password.size(),
                                        salt.data(), salt.size(), kCCPRFHmacAlgSHA256,
                                        Rounds, digest.data(), digest.size()) == kCCSuccess;
#elif defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                    nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) {
        throw runtime_error("无法打开系统密码哈希库。");
    }
    const bool ok = BCryptDeriveKeyPBKDF2(algorithm,
        reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
        static_cast<ULONG>(password.size()), salt.data(),
        static_cast<ULONG>(salt.size()), Rounds, digest.data(),
        static_cast<ULONG>(digest.size()), 0) == 0;
    BCryptCloseAlgorithmProvider(algorithm, 0);
#else
    const bool ok = PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                                    salt.data(), static_cast<int>(salt.size()), Rounds,
                                    EVP_sha256(), static_cast<int>(digest.size()),
                                    digest.data()) == 1;
#endif
    if (!ok) throw runtime_error("无法计算密码哈希。");
    return Version + toHex(digest.data(), digest.size());
}

bool PasswordHasher::verify(const string& password, const string& salt,
                            const string& expectedHash) {
    array<unsigned char, SaltSize> saltBytes{};
    if (!readSalt(salt, saltBytes)) return false;
    try {
        if (expectedHash.compare(0, Version.size(), Version) == 0) {
            return sameHash(hash(password, salt), expectedHash);
        }
        // 兼容小组原接口约定的旧版 SHA-256(salt + password) 记录。
        if (expectedHash.size() == DigestSize * 2) {
            return sameHash(sha256Hex(salt + password), expectedHash);
        }
    } catch (const exception&) {
        return false;
    }
    return false;
}

string sha256Hex(const string& input) {
    if (input.size() > UINT_MAX) throw invalid_argument("文件过大，无法校验。");
    array<unsigned char, DigestSize> digest{};
#if defined(__APPLE__)
    const bool ok = CC_SHA256(input.data(), static_cast<CC_LONG>(input.size()), digest.data())
                    != nullptr;
#elif defined(_WIN32)
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
        throw runtime_error("无法打开系统 SHA-256 库。");
    }
    const bool ok = BCryptHash(algorithm, nullptr, 0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(input.data())),
        static_cast<ULONG>(input.size()), digest.data(),
        static_cast<ULONG>(digest.size())) == 0;
    BCryptCloseAlgorithmProvider(algorithm, 0);
#else
    const bool ok = EVP_Digest(input.data(), input.size(), digest.data(),
                               nullptr, EVP_sha256(), nullptr) == 1;
#endif
    if (!ok) throw runtime_error("无法计算文件校验值。");
    return toHex(digest.data(), digest.size());
}

}  // namespace sms
