#pragma once
#include <filesystem>
#include <string>

// Platform layer: HTTP(S) download through urlmon.
namespace Net {
// url must already be validated (http/https, printable ASCII). Throws NetworkException.
void DownloadFile(const std::string& url, const std::filesystem::path& dest);
}  // namespace Net
