#include "programs/apps/Status.h"

#include <cstdio>
#include <iostream>

#include "core/System.h"
#include "platform/Console.h"
#include "platform/SysInfo.h"
#include "programs/PackageManager.h"
#include "users/User.h"
#include "users/UserManager.h"

void Status::OnStart(const Args& args) {
    ExpectArgs(args, 0, 0, "status");
    osVersion = SysInfo::OsVersion();
    cpuName = SysInfo::CpuName();
    SetTickRate(std::chrono::milliseconds(250));
    Console::Clear();
    Console::ShowCursor(false);
}

void Status::OnUpdate() {
    if (Console::KeyPressed()) Exit();
}

void Status::OnRender() {
    auto& sys = System::Instance();
    const User& user = sys.CurrentUser();
    auto mem = SysInfo::MemoryInfo();
    long long up = sys.UptimeSeconds();
    char uptime[32];
    std::snprintf(uptime, sizeof(uptime), "%02lld:%02lld:%02lld", up / 3600, (up / 60) % 60, up % 60);

    std::string programs;
    for (const auto& p : PackageManager::Instance().InstalledFor(user)) programs += p + " ";

    Console::MoveCursor(0, 0);
    std::cout << "VIRTOS status  (press any key to exit)\n"
              << "--------------------------------------\n"
              << "Host OS   : " << osVersion << '\n'
              << "CPU       : " << cpuName << '\n'
              << "Cores     : " << SysInfo::LogicalCores() << " logical\n"
              << "Memory    : " << mem.availableMB << " MB free / " << mem.totalMB << " MB total\n"
              << "Uptime    : " << uptime << '\n'
              << "User      : " << user.GetUserName() << " (" << user.Role() << ")\n"
              << "Users     : " << UserManager::Instance().All().size() << '\n'
              << "Programs  : " << programs << '\n';
    Console::ClearToEnd();
}
