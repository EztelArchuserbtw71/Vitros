#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "users/User.h"

// Demonstrates: Singleton pattern + Polymorphism (stores User and RootUser through one base pointer).
class UserManager {
public:
    static UserManager& Instance();
    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;
    UserManager(UserManager&&) = delete;
    UserManager& operator=(UserManager&&) = delete;

    void Load(const std::filesystem::path& file);
    bool HasUsers() const { return !users.empty(); }

    void CreateUser(const std::string& name, const std::string& password, bool root);
    void DeleteUser(const std::string& name);
    void Elevate(const std::string& name);
    void SetPassword(const std::string& name, const std::string& password);
    bool Authenticate(const std::string& name, const std::string& password) const;

    bool Exists(const std::string& name) const;
    const User& Get(const std::string& name) const;  // throws if missing
    std::vector<const User*> All() const;

    // 3-32 chars, letters/digits/underscore only, so a name can never inject a path.
    static bool IsValidUserName(const std::string& name);

private:
    UserManager() = default;
    void Save() const;
    std::vector<std::unique_ptr<User>>::iterator Find(const std::string& name);

    std::vector<std::unique_ptr<User>> users;
    std::filesystem::path file;
};
