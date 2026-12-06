#include "platform/Net.h"

#include <windows.h>
#include <objbase.h>
#include <urlmon.h>

#include <sstream>

#include "core/Exceptions.h"

namespace Net {
void DownloadFile(const std::string& url, const std::filesystem::path& dest) {
    // Called from a worker thread, which needs its own COM initialization.
    HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::wstring wideUrl(url.begin(), url.end());  // safe: caller guarantees ASCII
    HRESULT hr = URLDownloadToFileW(nullptr, wideUrl.c_str(), dest.wstring().c_str(), 0, nullptr);
    if (SUCCEEDED(init)) CoUninitialize();
    if (FAILED(hr)) {
        std::ostringstream msg;
        msg << "download failed (HRESULT 0x" << std::hex << static_cast<unsigned long>(hr) << ")";
        throw NetworkException(msg.str());
    }
}
}  // namespace Net
