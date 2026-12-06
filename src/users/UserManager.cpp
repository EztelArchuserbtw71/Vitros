#include "users/UserManager.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "core/Exceptions.h"
#include "core/StringUtil.h"
#include "fs/FileSystem.h"
#include "platform/Crypto.h"
#include "users/RootUser.h"

namespace {
// Builds the right subclass: this is where inheritance pays off.
std::unique_ptr<User> MakeUser(bool root, const std::string& name, const std::string& passHash, int id) {
    std::unique_ptr<User> user;
    if (root)
        user = std::make_unique<RootUser>();
    else
        user = std::make_unique<User>();
    user->SetUserName(name);
    user->SetPass(passHash);
    user->SetUserID(id);
    user->SetHomeDir("/home/" + name);
    return user;
}

std::vector<std::string> Split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, sep)) parts.push_back(part);
    return parts;
}
}  // namespace

UserManager& UserManager::Instance() {
    static UserManager instance;
    return instance;
}

bool UserManager::IsValidUserName(const std::string& name) {
    if (name.size() < 3 || name.size() > 32 || IsReservedDeviceName(name)) return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isalnum(c) || c == '_'; });
}

// users.dat line format: name|uid|isRoot|homeDir|salt$hash
void UserManager::Load(const std::filesystem::path& path) {
    file = path;
    users.clear();
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // edited in Notepad: \r would break the hash
        auto f = Split(line, '|');
        if (f.size() != 5 || !IsValidUserName(f[0]) || f[0] != ToLower(f[0]) || Exists(f[0]))
            continue;  // skip corrupt lines
        try {
            users.push_back(MakeUser(f[2] == "1", f[0], f[4], std::stoi(f[1])));
        } catch (const std::exception&) {
            continue;  // bad uid
        }
    }
}

void UserManager::Save() const {
    std::ostringstream out;
    for (const auto& u : users)
        out << u->GetUserName() << '|' << u->GetUserID() << '|' << (u->IsRoot() ? 1 : 0) << '|' << u->GetHomeDir()
            << '|' << u->GetPass() << '\n';
    FileSystem::WriteAtomic(file, out.str());
}

std::vector<std::unique_ptr<User>>::iterator UserManager::Find(const std::string& name) {
    std::string key = ToLower(name);
    return std::find_if(users.begin(), users.end(), [&](const auto& u) { return u->GetUserName() == key; });
}

bool UserManager::Exists(const std::string& name) const {
    std::string key = ToLower(name);
    return std::any_of(users.begin(), users.end(), [&](const auto& u) { return u->GetUserName() == key; });
}

const User& UserManager::Get(const std::string& name) const {
    std::string key = ToLower(name);
    for (const auto& u : users)
        if (u->GetUserName() == key) return *u;
    throw AuthenticationException("no such user: " + name);
}

std::vector<const User*> UserManager::All() const {
    std::vector<const User*> out;
    for (const auto& u : users) out.push_back(u.get());
    return out;
}

void UserManager::CreateUser(const std::string& rawName, const std::string& password, bool root) {
    std::string name = ToLower(rawName);
    if (!IsValidUserName(name))
        throw InvalidCommandException(
            "invalid username: use 3-32 letters, digits or _ (and not a device name like con or nul)");
    if (Exists(name)) throw InvalidCommandException("user already exists: " + name);

    int uid = 0;  // the first account (root) gets uid 0, everyone else 1000+
    if (!users.empty()) {
        uid = 1000;
        for (const auto& u : users) uid = std::max(uid, u->GetUserID() + 1);
    }
    // Create the folder first, so a failure here leaves no half-made account behind.
    std::filesystem::create_directories(FileSystem::Instance().HomeOf(name));
    users.push_back(MakeUser(root, name, Crypto::HashPassword(password), uid));
    Save();
}

void UserManager::DeleteUser(const std::string& name) {
    auto it = Find(name);
    if (it == users.end()) throw AuthenticationException("no such user: " + name);
    // The built-in root can never be deleted (or demoted), so the system always keeps at least one root.
    if ((*it)->GetUserName() == "root")
        throw PermissionDeniedException("permission denied: the built-in root account cannot be deleted");
    auto home = FileSystem::Instance().HomeOf((*it)->GetUserName());
    if (std::filesystem::exists(home)) FileSystem::Instance().RejectLinks(home);
    std::filesystem::remove_all(home);
    users.erase(it);
    Save();
}

void UserManager::Elevate(const std::string& name) {
    auto it = Find(name);
    if (it == users.end()) throw AuthenticationException("no such user: " + name);
    if ((*it)->IsRoot()) throw InvalidCommandException(name + " is already root");
    // Replace the User object with a RootUser carrying the same data.
    *it = MakeUser(true, (*it)->GetUserName(), (*it)->GetPass(), (*it)->GetUserID());
    Save();
}

void UserManager::SetPassword(const std::string& name, const std::string& password) {
    auto it = Find(name);
    if (it == users.end()) throw AuthenticationException("no such user: " + name);
    (*it)->SetPass(Crypto::HashPassword(password));
    Save();
}

bool UserManager::Authenticate(const std::string& name, const std::string& password) const {
    std::string key = ToLower(name);
    for (const auto& u : users)
        if (u->GetUserName() == key) return Crypto::VerifyPassword(password, u->GetPass());
    // Hash anyway so a wrong username takes as long as a wrong password.
    static const std::string dummy = Crypto::HashPassword("dummy");
    Crypto::VerifyPassword(password, dummy);
    return false;
}
