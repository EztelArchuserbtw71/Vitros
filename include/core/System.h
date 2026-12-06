#pragma once
#include <chrono>
#include <filesystem>
#include <string>

class User;

// Demonstrates: Singleton pattern (one global "kernel" state) + Encapsulation.
class System {
public:
    static System& Instance();
    System(const System&) = delete;
    System& operator=(const System&) = delete;
    System(System&&) = delete;
    System& operator=(System&&) = delete;

    void Boot();                      // create folders, load users and packages
    void Shutdown() { shuttingDown = true; }
    bool IsShuttingDown() const { return shuttingDown; }

    void Login(const std::string& userName) { currentUser = userName; }
    void Logout() { currentUser.clear(); }
    bool IsLoggedIn() const { return !currentUser.empty(); }
    const User& CurrentUser() const;  // throws if nobody is logged in
    void RequireRoot() const;         // throws PermissionDeniedException

    int NextProcessID() { return nextProcessID++; }
    long long UptimeSeconds() const;
    const std::filesystem::path& RootDir() const { return rootDir; }

private:
    System() = default;

    bool shuttingDown = false;
    std::string currentUser;          // a name, not a pointer, so it can never dangle
    int nextProcessID = 1;
    std::chrono::steady_clock::time_point bootTime = std::chrono::steady_clock::now();
    std::filesystem::path rootDir;
};
