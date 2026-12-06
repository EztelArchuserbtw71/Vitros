#include "programs/apps/TextEditor.h"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "core/StringUtil.h"
#include "fs/FileSystem.h"
#include "platform/Console.h"

namespace {
constexpr std::size_t kMaxLines = 10000;
constexpr std::size_t kMaxLineLength = 1024;
}  // namespace

void TextEditor::OnStart(const Args& args) {
    ExpectArgs(args, 1, 1, "edit <file>");
    fileName = args[0];
    auto& fsys = FileSystem::Instance();
    auto path = fsys.ResolveWrite(fileName);  // fail early if the user may not write here
    if (std::filesystem::exists(path)) {
        std::istringstream in(fsys.ReadText(fileName));
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);
        }
    }
    SetTickRate(std::chrono::milliseconds(0));
}

void TextEditor::OnRender() {
    Console::Clear();
    std::cout << "VIRTOS edit: " << fileName << (dirty ? "  [modified]" : "") << "\n"
              << "----------------------------------------\n";
    for (std::size_t i = 0; i < lines.size(); ++i)
        std::cout << std::right << std::setw(4) << (i + 1) << " | " << Printable(lines[i]) << '\n';
    std::cout << "----------------------------------------\n"
              << "text = append line   :a <text>  :e <n>  :d <n>  :w save  :q quit\n";
    if (!message.empty()) std::cout << message << '\n';
}

void TextEditor::OnUpdate() {
    std::string cmd;
    try {
        if (!Console::ReadLine("> ", cmd, kMaxLineLength)) return Exit();
        Handle(cmd);
    } catch (const VirtosException& e) {
        message = std::string("error: ") + e.what();
    }
}

void TextEditor::Handle(const std::string& cmd) {
    message.clear();
    if (cmd == ":q") {
        if (dirty && !quitWarned) {
            quitWarned = true;
            message = "Unsaved changes! :w to save, or :q again to discard.";
            return;
        }
        return Exit();
    }
    quitWarned = false;

    auto lineNumber = [&](const std::string& text) {
        std::size_t used = 0, n = 0;
        try {
            n = std::stoul(text, &used);
        } catch (const std::exception&) {
            used = 0;
        }
        if (used == 0 || used != text.size() || n < 1 || n > lines.size())
            throw InvalidCommandException("no such line: " + text);
        return n - 1;
    };
    if (cmd == ":e" || cmd == ":d") throw InvalidCommandException("usage: " + cmd + " <line number>");

    if (cmd == ":w") {
        std::ostringstream out;
        for (const auto& l : lines) out << l << '\n';
        FileSystem::Instance().WriteText(fileName, out.str());
        dirty = false;
        message = "Saved.";
    } else if (cmd.rfind(":e ", 0) == 0) {
        std::size_t index = lineNumber(cmd.substr(3));
        std::string text;
        if (Console::ReadLine("new text for line " + std::to_string(index + 1) + ": ", text, kMaxLineLength)) {
            lines[index] = text;
            dirty = true;
        }
    } else if (cmd.rfind(":d ", 0) == 0) {
        lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(lineNumber(cmd.substr(3))));
        dirty = true;
    } else if (cmd == ":a" || cmd.rfind(":a ", 0) == 0 || (!cmd.empty() && cmd[0] != ':')) {
        if (lines.size() >= kMaxLines) throw InvalidCommandException("file too long (max 10000 lines)");
        lines.push_back(cmd[0] == ':' ? (cmd.size() > 3 ? cmd.substr(3) : "") : cmd);
        dirty = true;
    } else if (!cmd.empty()) {
        message = "unknown command: " + cmd;
    }
}
