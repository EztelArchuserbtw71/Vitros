#include "programs/PredefinedProgram.h"

#include <iostream>
#include <thread>

#include "platform/Console.h"

namespace {
// Leaves the console usable even when the program throws.
struct ScreenGuard {
    ~ScreenGuard() {
        Console::FlushKeys();
        Console::ShowCursor(true);
        Console::Clear();
    }
};
}  // namespace

void PredefinedProgram::Run(const Args& args) {
    Console::ConsumeInterrupt();  // ignore a stale Ctrl+C from before we started
    running = true;
    OnStart(args);
    ScreenGuard guard;
    while (running) {
        OnRender();  // draw first so the user sees the state before we wait for input
        OnUpdate();
        if (Console::ConsumeInterrupt()) running = false;  // Ctrl+C quits the app, not VIRTOS
        if (running && tickRate.count() > 0) std::this_thread::sleep_for(tickRate);
    }
}
