#include "platform/Net.h"

#include <windows.h>
#include <objbase.h>
#include <urlmon.h>

#include <sstream>

#include "core/Exceptions.h"

namespace {
// urlmon calls OnProgress as data arrives; returning E_ABORT stops the download.
// Only OnProgress matters here; the other methods are required by the interface.
class ProgressCallback : public IBindStatusCallback {
public:
    explicit ProgressCallback(Net::Progress& progress) : progress(progress) {}
    bool tooLarge = false;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (riid == IID_IUnknown || riid == IID_IBindStatusCallback) {
            *object = static_cast<IBindStatusCallback*>(this);
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }
    // The object lives on the stack for the whole download, so reference counting is not needed.
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }

    HRESULT STDMETHODCALLTYPE OnProgress(ULONG done, ULONG total, ULONG, LPCWSTR) override {
        progress.received = done;
        progress.total = total;
        if (done > Net::kMaxDownloadBytes) tooLarge = true;
        return (progress.cancel || tooLarge) ? E_ABORT : S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnStartBinding(DWORD, IBinding*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetPriority(LONG*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE OnLowResource(DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnStopBinding(HRESULT, LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetBindInfo(DWORD*, BINDINFO*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE OnDataAvailable(DWORD, DWORD, FORMATETC*, STGMEDIUM*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnObjectAvailable(REFIID, IUnknown*) override { return S_OK; }

private:
    Net::Progress& progress;
};
}  // namespace

namespace Net {
void DownloadFile(const std::string& url, const std::filesystem::path& dest, Progress& progress) {
    // Called from a worker thread, which needs its own COM initialization.
    HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::wstring wideUrl(url.begin(), url.end());  // safe: caller guarantees ASCII
    ProgressCallback callback(progress);
    HRESULT hr = URLDownloadToFileW(nullptr, wideUrl.c_str(), dest.wstring().c_str(), 0, &callback);
    if (SUCCEEDED(init)) CoUninitialize();
    if (FAILED(hr)) {
        std::ostringstream msg;
        msg << "download failed: ";
        if (callback.tooLarge)
            msg << "file is larger than " << kMaxDownloadBytes / (1024 * 1024) << " MB";
        else if (hr == E_ABORT)
            msg << "cancelled";
        else
            switch (hr) {  // the common urlmon errors, in words a user can act on
                case INET_E_RESOURCE_NOT_FOUND:
                    msg << "could not reach the server (check the address and your internet)";
                    break;
                case INET_E_OBJECT_NOT_FOUND: msg << "the server has no such file (404)"; break;
                case INET_E_CONNECTION_TIMEOUT: msg << "the server took too long to answer"; break;
                case INET_E_DOWNLOAD_FAILURE: msg << "the connection broke during the download"; break;
                case INET_E_SECURITY_PROBLEM:
                case INET_E_INVALID_CERTIFICATE: msg << "secure connection failed (bad or expired certificate)"; break;
                case E_ACCESSDENIED: msg << "access denied"; break;
                default: msg << "error 0x" << std::hex << static_cast<unsigned long>(hr);
            }
        throw NetworkException(msg.str());
    }
}
}  // namespace Net
