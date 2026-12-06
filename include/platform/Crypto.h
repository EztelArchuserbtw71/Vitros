#pragma once
#include <cstddef>
#include <string>

// Platform layer: hashing and randomness come from Windows CNG (bcrypt), never hand-rolled.
// Demonstrates: Abstraction (callers just hash and verify; the CNG handles stay hidden in Crypto.cpp).
namespace Crypto {
std::string RandomHex(std::size_t bytes);
std::string Sha256Hex(const std::string& data);
bool ConstantTimeEquals(const std::string& a, const std::string& b);

// Stored form: "<salt hex>$<sha256(salt + password) hex>"
std::string HashPassword(const std::string& password);
bool VerifyPassword(const std::string& password, const std::string& stored);
}  // namespace Crypto
