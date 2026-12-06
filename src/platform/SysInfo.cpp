#include "platform/SysInfo.h"

#include <windows.h>

#include <vector>

namespace {
std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), out.data(), size, nullptr, nullptr);
    return out;
}
}  // namespace

namespace SysInfo {
std::filesystem::path ExecutableDir() {
    std::vector<wchar_t> buf(32768);
    DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
    return std::filesystem::path(std::wstring(buf.data(), len)).parent_path();
}

std::string OsVersion() {
    // GetVersionEx lies to unmanifested apps; RtlGetVersion reports the real version.
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    FARPROC proc = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    if (!proc) return "Windows (unknown version)";
    auto rtlGetVersion = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void (*)()>(proc));
    OSVERSIONINFOW info{};
    info.dwOSVersionInfoSize = sizeof(info);
    rtlGetVersion(&info);
    std::string name = info.dwBuildNumber >= 22000 ? "Windows 11" : "Windows " + std::to_string(info.dwMajorVersion);
    return name + " (" + std::to_string(info.dwMajorVersion) + "." + std::to_string(info.dwMinorVersion) + ", build " +
           std::to_string(info.dwBuildNumber) + ")";
}

std::string CpuName() {
    std::wstring buf(256, L'\0');
    DWORD bytes = static_cast<DWORD>(buf.size() * sizeof(wchar_t));
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString",
                     RRF_RT_REG_SZ, nullptr, buf.data(), &bytes) != ERROR_SUCCESS)
        return "unknown CPU";
    buf.resize(bytes / sizeof(wchar_t));
    while (!buf.empty() && (buf.back() == L'\0' || buf.back() == L' ')) buf.pop_back();
    return ToUtf8(buf);
}

unsigned LogicalCores() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    return info.dwNumberOfProcessors;
}

Memory MemoryInfo() {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return {status.ullTotalPhys / (1024 * 1024), status.ullAvailPhys / (1024 * 1024)};
}

bool IsLinkOrJunction(const std::filesystem::path& p) {
    DWORD attrs = GetFileAttributesW(p.wstring().c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT);
}
}  // namespace SysInfo
