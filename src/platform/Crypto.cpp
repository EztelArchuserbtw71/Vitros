#include "platform/Crypto.h"

#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <vector>

#include "core/Exceptions.h"

namespace {
std::string ToHex(const unsigned char* data, std::size_t size) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(size * 2);
    for (std::size_t i = 0; i < size; ++i) {
        hex += digits[data[i] >> 4];
        hex += digits[data[i] & 0x0F];
    }
    return hex;
}
}  // namespace

namespace Crypto {
std::string RandomHex(std::size_t bytes) {
    std::vector<unsigned char> buf(bytes);
    if (!BCRYPT_SUCCESS(BCryptGenRandom(nullptr, buf.data(), static_cast<ULONG>(buf.size()),
                                        BCRYPT_USE_SYSTEM_PREFERRED_RNG)))
        throw VirtosException("secure random generator failed");
    return ToHex(buf.data(), buf.size());
}

std::string Sha256Hex(const std::string& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0)))
        throw VirtosException("SHA-256 is not available");
    std::array<unsigned char, 32> digest{};
    NTSTATUS status = BCryptHash(alg, nullptr, 0,
                                 reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())),
                                 static_cast<ULONG>(data.size()), digest.data(), static_cast<ULONG>(digest.size()));
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!BCRYPT_SUCCESS(status)) throw VirtosException("SHA-256 hashing failed");
    return ToHex(digest.data(), digest.size());
}

// Looks at every byte so the time taken doesn't reveal where the first difference is.
bool ConstantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

std::string HashPassword(const std::string& password) {
    std::string salt = RandomHex(16);
    return salt + "$" + Sha256Hex(salt + password);
}

bool VerifyPassword(const std::string& password, const std::string& stored) {
    std::size_t sep = stored.find('$');
    if (sep == std::string::npos) return false;
    std::string salt = stored.substr(0, sep);
    return ConstantTimeEquals(Sha256Hex(salt + password), stored.substr(sep + 1));
}
}  // namespace Crypto
