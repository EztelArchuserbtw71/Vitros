#pragma once
#include <filesystem>
#include <string>
#include <vector>

class User;

struct PackageInfo {
    std::string name;
    std::string description;
};

// Demonstrates: Singleton pattern + Encapsulation (install records are private, changed only via methods).
// Root installs are GLOBAL (everyone); a normal user's installs are local to that user.
class PackageManager {
public:
    static PackageManager& Instance();
    PackageManager(const PackageManager&) = delete;
    PackageManager& operator=(const PackageManager&) = delete;
    PackageManager(PackageManager&&) = delete;
    PackageManager& operator=(PackageManager&&) = delete;

    void Load(const std::filesystem::path& file);
    const std::vector<PackageInfo>& Catalog() const;
    bool IsKnown(const std::string& program) const;
    bool IsInstalledFor(const std::string& program, const User& user) const;
    bool IsGlobal(const std::string& program) const;
    std::vector<std::string> InstalledFor(const User& user) const;

    void Install(const std::string& program, const User& user);
    void Remove(const std::string& program, const User& user);
    void RemoveOwner(const std::string& userName);  // when a user is deleted

private:
    PackageManager() = default;
    void Save() const;

    struct Entry {
        std::string program;
        std::string owner;  // "GLOBAL" or a username (usernames are lowercase, so no clash)
    };
    std::vector<Entry> entries;
    std::filesystem::path file;
};
