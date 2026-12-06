#include "programs/apps/Clock.h"

#include <cmath>
#include <ctime>
#include <iostream>

#include "platform/Console.h"

void Clock::OnStart(const Args& args) {
    const std::string usage = "clock [--tz <UTC offset, e.g. +8 or -3.5>]";
    ExpectArgs(args, 0, 2, usage);
    if (!args.empty()) {
        if (args.size() != 2 || args[0] != "--tz") throw InvalidCommandException("usage: " + usage);
        std::size_t used = 0;
        try {
            offsetHours = std::stod(args[1], &used);
        } catch (const std::exception&) {
            used = 0;
        }
        if (used != args[1].size() || !(offsetHours >= -12 && offsetHours <= 14))  // positive test also rejects nan
            throw InvalidCommandException("timezone offset must be a number between -12 and +14");
        useOffset = true;
    }
    SetTickRate(std::chrono::milliseconds(200));
    Console::Clear();
    Console::ShowCursor(false);
}

void Clock::OnUpdate() {
    if (Console::KeyPressed()) Exit();
}

void Clock::OnRender() {
    std::time_t now = std::time(nullptr);
    std::tm t{};
    std::string zone = "local time";
    if (useOffset) {
        std::time_t shifted = now + static_cast<std::time_t>(std::lround(offsetHours * 3600));
        gmtime_s(&t, &shifted);
        char label[24];
        std::snprintf(label, sizeof(label), "UTC%+g", offsetHours);
        zone = label;
    } else {
        localtime_s(&t, &now);
    }
    char date[64], clock[16];
    std::strftime(date, sizeof(date), "%A, %d %B %Y", &t);
    std::strftime(clock, sizeof(clock), "%H:%M:%S", &t);

    Console::MoveCursor(0, 0);
    std::cout << "\n    +----------------------------------+\n"
              << "    |  VIRTOS Clock                    |\n"
              << "    +----------------------------------+\n\n"
              << "         " << clock << "   (" << zone << ")\n\n"
              << "         " << date << "\n\n"
              << "    press any key to exit\n";
    Console::ClearToEnd();
}
