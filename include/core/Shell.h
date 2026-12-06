#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "programs/BaseProgram.h"

// Demonstrates: Polymorphism. The registry maps names to factories that build some BaseProgram
// subclass; Execute() runs it through a std::unique_ptr<BaseProgram> without knowing the real type.
class Shell {
public:
    using Factory = std::function<std::unique_ptr<BaseProgram>()>;
    struct Entry {
        Factory create;
        std::string usage;
        bool isPackage = false;  // must be installed through pkg before it can run
        bool rootOnly = false;   // hidden from non-root help (the command still checks for itself)
    };

    Shell();
    void Run();  // "wait for command" loop until logout or shutdown
    void Execute(const std::string& line);
    const std::unordered_map<std::string, Entry>& Commands() const { return registry; }
    const std::vector<std::string>& History() const { return history; }

    // Splits on whitespace; "double quotes" keep spaces together. Throws on an unterminated quote.
    static std::vector<std::string> Tokenize(const std::string& line);

private:
    template <class T>
    void Add(const std::string& name, const std::string& usage, bool isPackage = false, bool rootOnly = false) {
        registry[name] = Entry{[] { return std::make_unique<T>(); }, usage, isPackage, rootOnly};
    }
    std::string Prompt() const;

    std::unordered_map<std::string, Entry> registry;
    std::vector<std::string> history;  // this session only: cleared at each login
};
