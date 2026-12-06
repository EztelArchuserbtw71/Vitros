#pragma once
#include "programs/PredefinedProgram.h"

// Demonstrates: Inheritance from PredefinedProgram + Polymorphism (overrides OnUpdate/OnRender).
class Clock : public PredefinedProgram {
public:
    void OnUpdate() override;
    void OnRender() override;

protected:
    void OnStart(const Args& args) override;

private:
    bool useOffset = false;     // false = host local time
    double offsetHours = 0.0;   // UTC offset when useOffset is true
};
