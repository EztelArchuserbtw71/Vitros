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
        msg << "download failed: ";
        switch (hr) {  // the common urlmon errors, in words a user can act on
            case INET_E_RESOURCE_NOT_FOUND:
                msg << "could not reach the server (check the address and your internet)";
                break;
            case INET_E_OBJECT_NOT_FOUND: msg << "the server has no such file (404)"; break;
            case INET_E_CONNECTION_TIMEOUT: msg << "the server took too long to answer"; break;
            case INET_E_SECURITY_PROBLEM:
            case INET_E_INVALID_CERTIFICATE: msg << "secure connection failed (bad or expired certificate)"; break;
            case E_ACCESSDENIED: msg << "access denied"; break;
            default: msg << "error 0x" << std::hex << static_cast<unsigned long>(hr);
        }
        throw NetworkException(msg.str());
    }
}
}  // namespace Net
