#pragma once
#include "programs/BaseProgram.h"

// Demonstrates: Polymorphism. Thin BaseProgram subclasses; all real work (and the sandbox) is in FileSystem.

class PwdCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class CdCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class TreeCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class LsCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class MkdirCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class TouchCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class CatCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class CpCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class MvCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class RmCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
