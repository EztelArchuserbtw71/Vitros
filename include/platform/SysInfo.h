#pragma once
#include <filesystem>
#include <string>

// Platform layer: host machine information (Win32 APIs + registry).
namespace SysInfo {
std::filesystem::path ExecutableDir();
std::string OsVersion();
std::string CpuName();
unsigned LogicalCores();

struct Memory {
    unsigned long long totalMB = 0;
    unsigned long long availableMB = 0;
};
Memory MemoryInfo();
}  // namespace SysInfo
