#include "programs/builtin/FileCommands.h"

#include <iostream>

#include "core/StringUtil.h"
#include "fs/FileSystem.h"

void PwdCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 0, "pwd");
    std::cout << FileSystem::Instance().PromptPath() << '\n';
}

void CdCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 1, "cd [dir]");
    FileSystem::Instance().ChangeDir(args.empty() ? "" : args[0]);
}

void LsCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 1, "ls [path]");
    for (const auto& name : FileSystem::Instance().List(args.empty() ? "" : args[0])) std::cout << name << '\n';
}

void TreeCommand::Run(const Args& args) {
    ExpectArgs(args, 0, 1, "tree [path]");
    for (const auto& line : FileSystem::Instance().Tree(args.empty() ? "" : args[0])) std::cout << line << '\n';
}

void MkdirCommand::Run(const Args& args) {
    ExpectArgs(args, 1, 1, "mkdir <dir>");
    FileSystem::Instance().MakeDir(args[0]);
}

void TouchCommand::Run(const Args& args) {
    ExpectArgs(args, 1, 1, "touch <file>");
    FileSystem::Instance().Touch(args[0]);
}

void CatCommand::Run(const Args& args) {
    ExpectArgs(args, 1, 1, "cat <file>");
    std::string text = FileSystem::Instance().ReadText(args[0]);
    std::cout << Printable(text);  // never let file bytes drive the terminal
    if (!text.empty() && text.back() != '\n') std::cout << '\n';
}

void CpCommand::Run(const Args& args) {
    std::size_t first = !args.empty() && args[0] == "-r" ? 1 : 0;  // folders are always copied recursively
    ExpectArgs(args, first + 2, first + 2, "cp [-r] <source> <destination>");
    FileSystem::Instance().Copy(args[first], args[first + 1]);
}

void MvCommand::Run(const Args& args) {
    ExpectArgs(args, 2, 2, "mv <source> <destination>");
    FileSystem::Instance().Move(args[0], args[1]);
}

void RmCommand::Run(const Args& args) {
    bool recursive = !args.empty() && args[0] == "-r";
    ExpectArgs(args, recursive ? 2 : 1, recursive ? 2 : 1, "rm [-r] <path>");
    FileSystem::Instance().Remove(args[recursive ? 1 : 0], recursive);
}
