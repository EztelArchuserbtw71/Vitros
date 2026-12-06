#include "programs/builtin/NetCommands.h"

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <thread>

#include "core/StringUtil.h"
#include "fs/FileSystem.h"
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

    // Worker thread downloads; this thread shows a spinner. Exceptions cross back via exception_ptr.
    std::atomic<bool> done{false};
    std::exception_ptr error;
    std::thread worker([&] {
        try {
            Net::DownloadFile(url, dest);
        } catch (...) {
            error = std::current_exception();
        }
        done = true;
    });

    const char spinner[] = {'|', '/', '-', '\\'};
    for (int i = 0; !done; ++i) {
        std::cout << "\rDownloading... " << spinner[i % 4] << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    worker.join();
    std::cout << "\r                 \r";
    if (error) std::rethrow_exception(error);
    // urlmon can report success without writing the file, so check for ourselves.
    if (!fs::is_regular_file(dest)) throw NetworkException("download failed: the file could not be saved");
    std::cout << "Saved " << FileSystem::Instance().ToVirtual(dest) << " (" << fs::file_size(dest) << " bytes)\n";
}
