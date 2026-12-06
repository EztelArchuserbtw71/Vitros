#include "programs/builtin/ShellCommands.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

#include "core/Shell.h"
#include "core/System.h"
#include "platform/Console.h"
#include "programs/PackageManager.h"
#include "users/User.h"

void HelpCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "help");
    const User& user = System::Instance().CurrentUser();
    std::vector<std::string> builtins, programs;
    for (const auto& [name, entry] : shell.Commands()) {
        if (entry.rootOnly && !user.IsRoot()) continue;
        if (!entry.isPackage)
            builtins.push_back(name);
        else if (PackageManager::Instance().IsInstalledFor(name, user))
            programs.push_back(name);
    }
    std::sort(builtins.begin(), builtins.end());
    std::sort(programs.begin(), programs.end());

    auto print = [&](const std::vector<std::string>& names) {
        for (const auto& n : names)
            std::cout << "  " << std::left << std::setw(10) << n << shell.Commands().at(n).usage << '\n';
    };
    std::cout << "Built-in commands:\n";
    print(builtins);
    std::cout << "Installed programs:\n";
    print(programs);
}

void HistoryCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "history");
    const auto& lines = shell.History();
    for (std::size_t i = 0; i < lines.size(); ++i)
        std::cout << std::right << std::setw(4) << i + 1 << "  " << lines[i] << '\n';
}

void ClearCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "clear");
    Console::Clear();
}

void WhoamiCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "whoami");
    const User& user = System::Instance().CurrentUser();
    std::cout << user.GetUserName() << " (uid " << user.GetUserID() << ", " << user.Role() << ")\n";
}

void LogoutCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "logout");
    std::cout << "Goodbye, " << System::Instance().CurrentUser().GetUserName() << ".\n";
    System::Instance().Logout();
}

void ShutdownCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "shutdown");
    std::cout << "VIRTOS is shutting down...\n";
    System::Instance().Shutdown();
}
