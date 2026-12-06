#pragma once
#include <atomic>
#include <filesystem>
#include <string>

// Platform layer: HTTP(S) download through urlmon.
// Demonstrates: Abstraction + Polymorphism (Net.cpp implements the COM interface IBindStatusCallback).
namespace Net {
constexpr unsigned long long kMaxDownloadBytes = 50ull * 1024 * 1024;  // don't let one download fill the disk

// Shared between the download thread (writes) and the UI thread (reads, and can request cancel).
struct Progress {
    std::atomic<unsigned long long> received{0};
    std::atomic<unsigned long long> total{0};  // 0 when the server doesn't say
    std::atomic<bool> cancel{false};
};

// url must already be validated (http/https, printable ASCII). Throws NetworkException.
void DownloadFile(const std::string& url, const std::filesystem::path& dest, Progress& progress);
}  // namespace Net
