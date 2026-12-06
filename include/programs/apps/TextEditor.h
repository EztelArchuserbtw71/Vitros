#pragma once
#include <string>
#include <vector>

#include "programs/PredefinedProgram.h"

// Demonstrates: Inheritance from PredefinedProgram + Polymorphism. OnUpdate blocks on a command line,
// so the same render/update loop drives an interactive editor.
class TextEditor : public PredefinedProgram {
public:
    void OnUpdate() override;
    void OnRender() override;

protected:
    void OnStart(const Args& args) override;

private:
    void Handle(const std::string& cmd);

    std::string fileName;
    std::vector<std::string> lines;
    std::string message;
    bool dirty = false;
    bool quitWarned = false;
};
