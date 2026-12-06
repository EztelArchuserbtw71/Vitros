// Quick self-checks for the logic that is easy to get wrong: crypto, tokenizer, username rules, sandbox.
// Build target: virtos_selftest (run with ctest or directly).
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "core/Exceptions.h"
#include "core/Shell.h"
#include "core/StringUtil.h"
#include "fs/FileSystem.h"
#include "platform/Crypto.h"
#include "programs/PackageManager.h"
#include "users/UserManager.h"

namespace fs = std::filesystem;
static int failures = 0;
#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            std::cerr << "FAIL line " << __LINE__ << ": " #cond "\n"; \
            ++failures;                                               \
        }                                                             \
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

    // Escape codes from file contents must not reach the terminal; text, tabs and newlines must.
    CHECK(Printable("a\x1b[2Jb\x07") == "a?[2Jb?");
    CHECK(Printable("x\ty\r\nz\n") == "x\ty\r\nz\n");
    CHECK(Printable("lone\rcr") == "lone?cr");
    CHECK(Printable("caf\xC3\xA9") == "caf\xC3\xA9");  // UTF-8 untouched

    CHECK(UserManager::IsValidUserName("bob_1"));
    CHECK(!UserManager::IsValidUserName("ab"));
    CHECK(!UserManager::IsValidUserName("..\\evil"));
    CHECK(!UserManager::IsValidUserName(std::string(33, 'a')));
    CHECK(!UserManager::IsValidUserName("con") && !UserManager::IsValidUserName("NUL") &&
          !UserManager::IsValidUserName("com1"));
    CHECK(UserManager::IsValidUserName("console"));

    fs::path root = fs::temp_directory_path() / "virtos_selftest_root";
    fs::remove_all(root);
    fs::create_directories(root / "home" / "bob");
    auto& vfs = FileSystem::Instance();
    vfs.Init(root);
    CHECK(vfs.ToVirtual(vfs.Resolve("/home/bob")) == "/home/bob");
    CHECK(vfs.ToVirtual(vfs.Resolve("home\\bob\\..\\bob\\new.txt")) == "/home/bob/new.txt");
    CHECK(vfs.ToVirtual(vfs.Resolve("/")) == "/");
    CHECK(Throws<FileSystemException>([&] { vfs.Resolve(""); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("..\\..\\.."); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("/../.."); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("C:\\Windows"); }));
    CHECK(vfs.ToVirtual(vfs.Resolve("\\\\server\\share")) == "/server/share");  // leading slashes = VIRTOS root
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("home/nope/../../../x"); }));
    CHECK(Throws<FileSystemException>([&] { vfs.Resolve("home/bob/con.txt"); }));

    // A junction inside the sandbox pointing outside must never be followed by rm -r / cp.
    fs::path canary = fs::temp_directory_path() / "virtos_selftest_canary";
    fs::create_directories(canary);
    std::ofstream(canary / "precious.txt") << "alive";
    fs::path link = root / "home" / "bob" / "trap" / "link";
    fs::create_directories(link.parent_path());
    std::string cmd = "mklink /J \"" + link.string() + "\" \"" + canary.string() + "\" >nul";
    CHECK(std::system(cmd.c_str()) == 0);
    CHECK(Throws<PermissionDeniedException>([&] { vfs.RejectLinks(root / "home" / "bob"); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.RejectLinks(link); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("/home/bob/trap/link"); }));
    CHECK(Throws<PermissionDeniedException>([&] { vfs.Resolve("/home/bob/trap/link/precious.txt"); }));
    CHECK(vfs.ToVirtual(vfs.Resolve("/home/bob/trap")) == "/home/bob/trap");
    fs::remove(link);  // removes only the junction itself
    CHECK(fs::exists(canary / "precious.txt"));
    fs::remove_all(canary);

    // Data files edited by hand: Windows line endings, junk lines, and no "pkg" line (used to crash boot).
    fs::path users = root / "users.dat", packages = root / "packages.dat";
    std::ofstream(users, std::ios::binary) << "bob|1000|0|/home/bob|" << Crypto::HashPassword("pw12") << "\r\n";
    std::ofstream(packages, std::ios::binary) << "snake,bob\r\njunk\r\nedit,ghost\r\nclock,BOB\r\n";
    UserManager::Instance().Load(users);
    CHECK(UserManager::Instance().Authenticate("bob", "pw12"));
    CHECK(!Throws<std::exception>([&] { PackageManager::Instance().Load(packages); }));
    const User& bob = UserManager::Instance().Get("bob");
    CHECK(PackageManager::Instance().IsInstalledFor("pkg", bob) &&
          PackageManager::Instance().IsInstalledFor("snake", bob));
    CHECK(!PackageManager::Instance().IsInstalledFor("edit", bob) &&
          !PackageManager::Instance().IsInstalledFor("clock", bob));
    fs::remove_all(root);

    std::cout << (failures ? "selftest FAILED\n" : "selftest passed\n");
    return failures ? 1 : 0;
}
