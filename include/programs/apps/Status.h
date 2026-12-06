#pragma once
#include "programs/PredefinedProgram.h"

// Demonstrates: Inheritance from PredefinedProgram + Polymorphism (overrides OnUpdate/OnRender).
class Status : public PredefinedProgram {
public:
    void OnUpdate() override;
    void OnRender() override;

protected:
    void OnStart(const Args& args) override;

private:
    std::string osVersion, cpuName;  // static facts, read once
};
