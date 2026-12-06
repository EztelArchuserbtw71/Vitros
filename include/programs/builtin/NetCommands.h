#pragma once
#include "programs/BaseProgram.h"

// Demonstrates: Polymorphism + threads (download runs on a worker std::thread).
class DownloadCommand : public BaseProgram {
public:
    void Run(const Args& args) override;
};
