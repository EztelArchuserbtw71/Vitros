#pragma once
#include <chrono>

#include "programs/BaseProgram.h"

// Demonstrates: Inheritance + Abstraction (Template Method: Run() owns the loop,
// subclasses fill in OnUpdate/OnRender).
class PredefinedProgram : public BaseProgram {
public:
    void Run(const Args& args) override;  // render/update loop until Exit()
    virtual void OnUpdate() = 0;
    virtual void OnRender() = 0;

protected:
    virtual void OnStart(const Args& /*args*/) {}
    void Exit() { running = false; }
    void SetTickRate(std::chrono::milliseconds ms) { tickRate = ms; }

private:
    bool running = false;
    std::chrono::milliseconds tickRate{100};
};
