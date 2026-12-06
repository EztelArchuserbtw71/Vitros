#pragma once
#include "programs/BaseProgram.h"

// Demonstrates: Polymorphism + Exception handling (root-only commands throw PermissionDeniedException).

class UseraddCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class UserdelCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class PasswdCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class SuCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class ElevateCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
class UsersCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
