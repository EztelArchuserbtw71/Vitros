#pragma once
#include <filesystem>
#include <string>

// Platform layer: host machine information (Win32 APIs + registry).
// Demonstrates: Abstraction (Status asks for "CPU name"; the registry lookup stays hidden).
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

// True for symlinks and junctions. Needed because MinGW's std::filesystem does not see
// junctions as links and would follow them during remove_all/copy.
bool IsLinkOrJunction(const std::filesystem::path& p);
}  // namespace SysInfo
