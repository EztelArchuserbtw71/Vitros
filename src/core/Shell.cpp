#include "core/Shell.h"

#include <filesystem>
#include <iostream>

#include "core/Exceptions.h"
#include "core/System.h"
#include "fs/FileSystem.h"
#include "platform/Console.h"
#include "programs/PackageManager.h"
#include "programs/apps/Clock.h"
#include "programs/apps/Snake.h"
#include "programs/apps/Status.h"
#include "programs/apps/TextEditor.h"
#include "programs/builtin/FileCommands.h"
#include "programs/builtin/NetCommands.h"
#include "programs/builtin/PkgCommand.h"
#include "programs/builtin/ShellCommands.h"
#include "programs/builtin/UserCommands.h"
#include "users/User.h"

namespace {
constexpr std::size_t kMaxTokens = 64;
constexpr std::size_t kMaxHistory = 100;
}  // namespace

Shell::Shell() {
    registry["help"] = Entry{[this] { return std::make_unique<HelpCommand>(*this); }, "list commands", false, false};
    registry["history"] =
        Entry{[this] { return std::make_unique<HistoryCommand>(*this); }, "commands typed this session", false, false};
    Add<ClearCommand>("clear", "clear the screen");
    Add<WhoamiCommand>("whoami", "show the current user");
    Add<LogoutCommand>("logout", "end the session, back to login");
    Add<LogoutCommand>("login", "same as logout: return to the login screen");
    Add<ShutdownCommand>("shutdown", "turn VIRTOS off");
    Add<ShutdownCommand>("exit", "same as shutdown");

    Add<PwdCommand>("pwd", "print working directory");
    Add<CdCommand>("cd", "cd [dir]  change directory (no arg = home)");
    Add<LsCommand>("ls", "ls [path]  list a directory");
    Add<TreeCommand>("tree", "tree [path]  show folders as a tree");
    Add<MkdirCommand>("mkdir", "mkdir <dir>");
    Add<TouchCommand>("touch", "touch <file>  create or update a file");
    Add<CatCommand>("cat", "cat <file>  print a file");
    Add<CpCommand>("cp", "cp [-r] <src> <dst>");
    Add<MvCommand>("mv", "mv <src> <dst>");
    Add<RmCommand>("rm", "rm [-r] <path>");

    Add<UseraddCommand>("useradd", "useradd <name>  (root)", false, true);
    Add<UserdelCommand>("userdel", "userdel <name>  (root)", false, true);
    Add<PasswdCommand>("passwd", "passwd [name]  change a password");
    Add<SuCommand>("su", "su <name>  switch user");
    Add<ElevateCommand>("elevate", "elevate <name>  make a user root (root)", false, true);
    Add<UsersCommand>("users", "list accounts");
    Add<DownloadCommand>("download", "download <url> <filename>");

    // Installable programs: they only run once 'pkg install' has been done.
    Add<PkgCommand>("pkg", "pkg list | install <name> | remove <name>", true);
    Add<TextEditor>("edit", "edit <file>  line editor", true);
    Add<Clock>("clock", "clock [--tz +8]  live clock", true);
    Add<Status>("status", "system information", true);
    Add<Snake>("snake", "play snake", true);
}

std::vector<std::string> Shell::Tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false, hasToken = false;
    for (char c : line) {
        if (c == '"') {
            inQuotes = !inQuotes;
            hasToken = true;  // "" is a real (empty) argument
        } else if (!inQuotes && (c == ' ' || c == '\t')) {
            if (hasToken) tokens.push_back(current);
            current.clear();
            hasToken = false;
        } else {
            current += c;
            hasToken = true;
        }
    }
    if (inQuotes) throw InvalidCommandException("unterminated quote");
    if (hasToken) tokens.push_back(current);
    if (tokens.size() > kMaxTokens) throw InvalidCommandException("too many arguments");
    return tokens;
}

std::string Shell::Prompt() const {
    const User& user = System::Instance().CurrentUser();
    return user.GetUserName() + "@virtos:" + FileSystem::Instance().PromptPath() + (user.IsRoot() ? "# " : "$ ");
}

void Shell::Execute(const std::string& line) {
    auto tokens = Tokenize(line);
    if (tokens.empty()) return;

    auto it = registry.find(tokens[0]);
    if (it == registry.end()) throw InvalidCommandException("Invalid command: " + tokens[0] + " (type 'help')");
    auto& sys = System::Instance();
    if (it->second.isPackage && !PackageManager::Instance().IsInstalledFor(tokens[0], sys.CurrentUser()))
        throw ProgramNotInstalledException(tokens[0] + " is not installed (try 'pkg install " + tokens[0] + "')");

    // Polymorphism: we hold a BaseProgram pointer; the virtual Run() picks the real command.
    std::unique_ptr<BaseProgram> process = it->second.create();
    process->SetProcessID(sys.NextProcessID());
    process->SetProcessName(tokens[0]);
    process->Run(Args(tokens.begin() + 1, tokens.end()));  // blocks: one program at a time
}

void Shell::Run() {
    auto& sys = System::Instance();
    std::cout << "\nWelcome to VIRTOS, " << sys.CurrentUser().GetUserName() << ". Type 'help' for commands.\n\n";
    history.clear();  // a new login must not see the previous user's commands
    while (sys.IsLoggedIn() && !sys.IsShuttingDown()) {
        // The shell boundary: no error from a command may escape and crash VIRTOS.
        try {
            std::string line;
            if (!Console::ReadLine(Prompt(), line)) {
                sys.Shutdown();  // input ended (e.g. piped script finished)
                break;
            }
            if (line.find_first_not_of(" \t") != std::string::npos) {
                if (history.size() == kMaxHistory) history.erase(history.begin());
                history.push_back(line);
            }
            Execute(line);
        } catch (const VirtosException& e) {
            std::cout << e.what() << '\n';
        } catch (const std::filesystem::filesystem_error& e) {
            std::cout << "file system error: " << e.code().message() << '\n';  // no host paths leak out
        } catch (const std::exception& e) {
            std::cout << "unexpected error: " << e.what() << '\n';
        } catch (...) {
            std::cout << "unexpected error\n";
        }
    }
}
