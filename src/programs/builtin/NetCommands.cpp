#include "programs/builtin/NetCommands.h"

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <thread>

#include "core/StringUtil.h"
#include "fs/FileSystem.h"
#include "platform/Console.h"
#include "platform/Net.h"

namespace fs = std::filesystem;

void DownloadCommand::Run(const Args& args) {
    ExpectArgs(args, 2, 2, "download <url> <filename>");
    const std::string& url = args[0];
    std::string lower = ToLower(url);
    if (lower.rfind("http://", 0) != 0 && lower.rfind("https://", 0) != 0)
        throw NetworkException("only http:// and https:// URLs are allowed");
    if (url.size() > 2048) throw NetworkException("URL too long");
    for (unsigned char c : url)
        if (c <= 0x20 || c >= 0x7F) throw NetworkException("URL contains invalid characters");

    fs::path dest = FileSystem::Instance().ResolveWrite(args[1]);  // sandbox + permission check
    if (fs::is_directory(dest)) throw FileSystemException("destination is a directory: " + args[1]);
    if (!fs::is_directory(dest.parent_path())) throw FileSystemException("no such directory for: " + args[1]);

    // Download into "<name>.part" and rename only on success: a failed or cancelled download
    // then never leaves half a file behind, or destroys a file that was already there.
    fs::path part = dest;
    part += ".part";

    // Worker thread downloads; this thread shows progress and watches for Ctrl+C.
    // Exceptions cross back via exception_ptr.
    Net::Progress progress;
    std::atomic<bool> done{false};
    std::exception_ptr error;
    std::thread worker([&] {
        try {
            Net::DownloadFile(url, part, progress);
        } catch (...) {
            error = std::current_exception();
        }
        done = true;
    });

    const std::string spinner = "|/-\\";
    for (int i = 0; !done; ++i) {
        if (Console::ConsumeInterrupt()) progress.cancel = true;  // the worker stops at its next progress report
        unsigned long long got = progress.received / 1024, total = progress.total / 1024;
        std::cout << "\rDownloading " << spinner[i % 4] << ' ' << got << " KB";
        if (total > 0) std::cout << " of " << total << " KB (" << got * 100 / total << "%)";
        std::cout << "  (Ctrl+C to cancel)   " << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    worker.join();
    std::cout << "\r\x1b[K";  // erase the progress line
    // urlmon can report success without writing the file, so check for ourselves.
    if (error || !fs::is_regular_file(part)) {
        std::error_code ignored;
        fs::remove(part, ignored);
        if (error) std::rethrow_exception(error);
        throw NetworkException("download failed: the file could not be saved");
    }
    fs::rename(part, dest);
    std::cout << "Saved " << FileSystem::Instance().ToVirtual(dest) << " (" << fs::file_size(dest) << " bytes)\n";
}
