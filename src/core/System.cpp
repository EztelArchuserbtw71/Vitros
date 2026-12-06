#include "core/System.h"

#include "core/Exceptions.h"
#include "fs/FileSystem.h"
#include "platform/SysInfo.h"
#include "programs/PackageManager.h"
#include "users/UserManager.h"

namespace fs = std::filesystem;

System& System::Instance() {
    static System instance;  // Meyers singleton: created on first use, thread-safe since C++11
    return instance;
}

void System::Boot() {
    bootTime = std::chrono::steady_clock::now();
    rootDir = SysInfo::ExecutableDir() / "virtos_root";
    fs::create_directories(rootDir / "system");
    fs::create_directories(rootDir / "home");
    fs::create_directories(rootDir / "public");

    FileSystem::Instance().Init(rootDir);
    UserManager::Instance().Load(rootDir / "system" / "users.dat");
    PackageManager::Instance().Load(rootDir / "system" / "packages.dat");
}

const User& System::CurrentUser() const {
    if (currentUser.empty()) throw AuthenticationException("no user is logged in");
    return UserManager::Instance().Get(currentUser);
}

void System::RequireRoot() const {
    if (!CurrentUser().IsRoot()) throw PermissionDeniedException("permission denied: this command requires root");
}

long long System::UptimeSeconds() const {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - bootTime).count();
}
