// Quick self-checks for the logic that is easy to get wrong: crypto, tokenizer, username rules, sandbox.
// Build target: virtos_selftest (run with ctest or directly).
#include <filesystem>
#include <iostream>

#include "core/Exceptions.h"
#include "core/Shell.h"
#include "fs/FileSystem.h"
#include "platform/Crypto.h"
#include "users/UserManager.h"

namespace fs = std::filesystem;
static int failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::cerr << "FAIL line " << __LINE__ << ": " #cond "\n";       \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

template <class E, class F>
bool Throws(F f) {
    try {
        f();
    } catch (const E&) {
        return true;
    } catch (...) {
    }
    return false;
}

int main() {
    // SHA-256 known-answer test ("abc")
    CHECK(Crypto::Sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    std::string stored = Crypto::HashPassword("hunter2");
    CHECK(stored.find("hunter2") == std::string::npos);
    CHECK(Crypto::VerifyPassword("hunter2", stored));
    CHECK(!Crypto::VerifyPassword("hunter3", stored));
    CHECK(Crypto::HashPassword("x") != Crypto::HashPassword("x"));  // salted
    CHECK(Crypto::ConstantTimeEquals("abc", "abc") && !Crypto::ConstantTimeEquals("abc", "abd"));

    auto t = Shell::Tokenize(R"(cp "my file.txt"  dest "")");
    CHECK(t.size() == 4 && t[1] == "my file.txt" && t[2] == "dest" && t[3].empty());
    CHECK(Throws<InvalidCommandException>([] { Shell::Tokenize("cat \"oops"); }));

    CHECK(UserManager::IsValidUserName("bob_1"));
    CHECK(!UserManager::IsValidUserName("ab"));
    CHECK(!UserManager::IsValidUserName("..\\evil"));
    CHECK(!UserManager::IsValidUserName(std::string(33, 'a')));

    fs::path root = fs::temp_directory_path() / "virtos_selftest_root";
    fs::remove_all(root);
    fs::create_directories(root / "home" / "bob");
    auto& vfs = FileSystem::Instance();
    vfs.Init(root);
    CHECK(vfs.ToVirtual(vfs.Resolve("/home/bob")) == "/home/bob");
    CHECK(vfs.ToVirtual(vfs.Resolve("home\\bob\\..\\bob\\new.txt")) == "/home/bob/new.txt");
    CHECK(vfs.ToVirtual(vfs.Resolve("/")) == "/");
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("..\\..\\.."); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("/../.."); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("C:\\Windows"); }));
    CHECK(vfs.ToVirtual(vfs.Resolve("\\\\server\\share")) == "/server/share");  // leading slashes = VIRTOS root
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("home/nope/../../../x"); }));
    CHECK(Throws<FileSystemException>([&] { vfs.Resolve("home/bob/con.txt"); }));
    fs::remove_all(root);

    std::cout << (failures ? "selftest FAILED\n" : "selftest passed\n");
    return failures ? 1 : 0;
}
