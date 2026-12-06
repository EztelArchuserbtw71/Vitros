#pragma once
#include "programs/BaseProgram.h"

// Demonstrates: Polymorphism. The package manager front end; the data lives in the PackageManager singleton.
class PkgCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
