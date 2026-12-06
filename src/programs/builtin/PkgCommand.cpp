#include "programs/builtin/PkgCommand.h"

#include <iomanip>
#include <iostream>

#include "core/System.h"
#include "programs/PackageManager.h"
#include "users/User.h"

void PkgCommand::Run(const Args& args) {
    const std::string usage = "pkg list | pkg install <name> | pkg remove <name>";
    if (args.empty()) throw InvalidCommandException("usage: " + usage);
    auto& pm = PackageManager::Instance();
    const User& user = System::Instance().CurrentUser();

    if (args[0] == "list") {
        ExpectArgs(args, 1, 1, usage);
        for (const auto& p : pm.Catalog()) {
            std::string state = !pm.IsInstalledFor(p.name, user) ? "" : pm.IsGlobal(p.name) ? "[global]" : "[local]";
            std::cout << "  " << std::left << std::setw(8) << p.name << std::setw(10) << state << p.description << '\n';
        }
    } else if (args[0] == "install") {
        ExpectArgs(args, 2, 2, usage);
        pm.Install(args[1], user);
        std::cout << args[1] << " installed "
                  << (user.IsRoot() ? "globally (all users)" : "for " + user.GetUserName() + " only") << ".\n";
    } else if (args[0] == "remove") {
        ExpectArgs(args, 2, 2, usage);
        pm.Remove(args[1], user);
        std::cout << args[1] << " removed.\n";
    } else {
        throw InvalidCommandException("usage: " + usage);
    }
}
