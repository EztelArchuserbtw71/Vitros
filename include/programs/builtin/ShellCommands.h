#pragma once
#include "programs/BaseProgram.h"

class Shell;

// Demonstrates: Inheritance + Polymorphism. Each command is a tiny BaseProgram subclass.

class HelpCommand : public BaseProgram {
public:
    explicit HelpCommand(const Shell& shell) : shell(shell) {}
    void Run(const Args& args) override;

private:
    const Shell& shell;
};

class HistoryCommand : public BaseProgram {
public:
    explicit HistoryCommand(const Shell& shell) : shell(shell) {}
    void Run(const Args& args) override;

private:
    const Shell& shell;
};

class ClearCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};

class WhoamiCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};

// logout is not special-cased by the shell: it is just a process that ends the session.
class LogoutCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};

class ShutdownCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
