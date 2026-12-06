// VIRTOS entry point. Follows the original flowchart:
// Start -> init system -> first launch? create root -> login loop -> shell (wait/execute) -> ...
#include <chrono>
#include <iostream>
#include <thread>

#include "core/Exceptions.h"
#include "core/Shell.h"
#include "core/System.h"
#include "fs/FileSystem.h"
#include "platform/Console.h"
#include "users/UserManager.h"

namespace {
void Banner() {
    std::cout << R"(
 __     __ ___  ____   _____   ___   ____
 \ \   / /|_ _||  _ \ |_   _| / _ \ / ___|
  \ \ / /  | | | |_) |  | |  | | | |\___ \
   \ V /   | | |  _ <   | |  | |_| | ___) |
    \_/   |___||_| \_\  |_|   \___/ |____/
         a simulated operating system
)" << '\n';
}

// Returns false if input ended before root was created.
bool FirstLaunch() {
    std::cout << "First launch detected. Create the password for the 'root' account.\n";
    for (;;) {
        try {
            std::string password;
            if (!Console::ReadNewPassword(password)) return false;
            UserManager::Instance().CreateUser("root", password, true);
            std::cout << "Root account created.\n\n";
            return true;
        } catch (const VirtosException& e) {
            std::cout << e.what() << ". Try again.\n";
        }
    }
}

// Returns false if input ended.
bool Login() {
    int failures = 0;
    for (;;) {
        try {
            std::string name, password;
            if (!Console::ReadLine("login: ", name, 64) || !Console::ReadPassword("password: ", password)) return false;
            if (UserManager::Instance().Authenticate(name, password)) {
                System::Instance().Login(UserManager::Instance().Get(name).GetUserName());
                FileSystem::Instance().ResetCwd();
                return true;
            }
            std::cout << "Not Authorized\n";
        } catch (const VirtosException& e) {
            std::cout << e.what() << '\n';
        }
        if (++failures % 3 == 0) {  // slow down password guessing
            std::cout << "Too many failed attempts. Please wait 5 seconds...\n";
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}
}  // namespace

int main() {
    Console::Init();
    try {
        auto& sys = System::Instance();
        Banner();
        sys.Boot();
        if (!UserManager::Instance().HasUsers() && !FirstLaunch()) return 0;

        Shell shell;
        while (!sys.IsShuttingDown()) {
            if (!Login()) break;
            shell.Run();
        }
        std::cout << "Bye.\n";
        return 0;
    } catch (const std::exception& e) {
        // Only boot failures (e.g. no write access next to the exe) can reach here.
        std::cerr << "VIRTOS failed to start: " << e.what() << '\n';
        return 1;
    }
}
