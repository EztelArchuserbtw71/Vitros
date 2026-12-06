#include "programs/builtin/UserCommands.h"

#include <iomanip>
#include <iostream>

#include "core/StringUtil.h"
#include "core/System.h"
#include "fs/FileSystem.h"
#include "platform/Console.h"
#include "programs/PackageManager.h"
#include "users/RootUser.h"
#include "users/UserManager.h"

void UseraddCommand::Run(const Args& args) {
    System::Instance().RequireRoot();
    ExpectArgs(args, 1, 1, "useradd <name>");
    if (!UserManager::IsValidUserName(args[0]))
        throw InvalidCommandException(
            "invalid username: use 3-32 letters, digits or _ (and not a device name like con or nul)");
    if (UserManager::Instance().Exists(args[0])) throw InvalidCommandException("user already exists: " + args[0]);
    std::string password;
    if (!Console::ReadNewPassword(password)) throw VirtosException("cancelled");
    UserManager::Instance().CreateUser(args[0], password, false);
    std::cout << "User " << ToLower(args[0]) << " created.\n";
}

void UserdelCommand::Run(const Args& args) {
    auto& sys = System::Instance();
    sys.RequireRoot();
    ExpectArgs(args, 1, 1, "userdel <name>");
    std::string name = ToLower(args[0]);
    if (name == sys.CurrentUser().GetUserName())
        throw PermissionDeniedException("permission denied: you cannot delete yourself");
    UserManager::Instance().DeleteUser(name);
    PackageManager::Instance().RemoveOwner(name);
    std::cout << "User " << name << " deleted.\n";
}

void PasswdCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 1, "passwd [name]");
    auto& sys = System::Instance();
    std::string self = sys.CurrentUser().GetUserName();
    std::string target = args.empty() ? self : ToLower(args[0]);
    if (target != self) {
        sys.RequireRoot();
        UserManager::Instance().Get(target);  // throws if missing
    } else {
        std::string current;
        if (!Console::ReadPassword("Current password: ", current) ||
            !UserManager::Instance().Authenticate(self, current))
            throw AuthenticationException("Not Authorized");
    }
    std::string password;
    if (!Console::ReadNewPassword(password)) throw VirtosException("cancelled");
    UserManager::Instance().SetPassword(target, password);
    std::cout << "Password updated for " << target << ".\n";
}

void SuCommand::Run(const Args& args) {
    ExpectArgs(args, 1, 1, "su <name>");
    auto& sys = System::Instance();
    const User& target = UserManager::Instance().Get(args[0]);
    if (!sys.CurrentUser().IsRoot()) {  // root may switch without a password, like Unix
        std::string pw;
        if (!Console::ReadPassword("Password: ", pw) || !UserManager::Instance().Authenticate(target.GetUserName(), pw))
            throw AuthenticationException("Not Authorized");
    }
    sys.Login(target.GetUserName());
    FileSystem::Instance().ResetCwd();
}

void ElevateCommand::Run(const Args& args) {
    System::Instance().RequireRoot();
    ExpectArgs(args, 1, 1, "elevate <name>");
    UserManager::Instance().Elevate(args[0]);
    std::cout << ToLower(args[0]) << " is now root.\n";
}

void UsersCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "users");
    std::cout << std::left << std::setw(34) << "NAME" << std::setw(8) << "UID"
              << "ROLE\n";
    for (const User* u : UserManager::Instance().All()) {
        std::cout << std::setw(34) << u->GetUserName() << std::setw(8) << u->GetUserID() << u->Role();  // virtual call
        // dynamic_cast shows the real runtime type behind the User* pointer.
        if (auto root = dynamic_cast<const RootUser*>(u); root && root->IsPasswordProtected())
            std::cout << " (password protected)";
        std::cout << '\n';
    }
}
