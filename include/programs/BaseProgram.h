#pragma once
#include <string>
#include <vector>

#include "core/Exceptions.h"

using Args = std::vector<std::string>;

// Demonstrates: Abstraction (pure virtual Run) + Encapsulation (private PID/name).
// Every shell command is a BaseProgram; the shell only ever calls Run() through this base type (Polymorphism).
class BaseProgram {
public:
    virtual ~BaseProgram() = default;

    int GetProcessID() const { return processID; }
    void SetProcessID(int id) { processID = id; }
    std::string GetProcessName() const { return processName; }
    void SetProcessName(const std::string& name) { processName = name; }

    virtual void Run(const Args& args) = 0;

protected:
    static void ExpectArgs(const Args& args, std::size_t min, std::size_t max, const std::string& usage) {
        if (args.size() < min || args.size() > max) throw InvalidCommandException("usage: " + usage);
    }

private:
    int processID = 0;
    std::string processName;
};
