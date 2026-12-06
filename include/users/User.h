#pragma once
#include <string>

// Demonstrates: Encapsulation (all state private, accessed only via getters/setters)
// and is the base class for Inheritance (RootUser).
class User {
public:
    virtual ~User() = default;

    bool IsRoot() const { return isRoot; }
    void SetRoot(bool value) { isRoot = value; }

    std::string GetUserName() const { return userName; }
    void SetUserName(const std::string& value) { userName = value; }

    // Holds "salt$sha256hex", never the plaintext password.
    std::string GetPass() const { return pass; }
    void SetPass(const std::string& value) { pass = value; }

    int GetUserID() const { return userID; }
    void SetUserID(int value) { userID = value; }

    std::string GetHomeDir() const { return homeDir; }
    void SetHomeDir(const std::string& value) { homeDir = value; }

    // Polymorphism: RootUser overrides this.
    virtual std::string Role() const { return "user"; }

private:
    bool isRoot = false;
    std::string userName;
    std::string pass;
    int userID = 0;
    std::string homeDir;
};
