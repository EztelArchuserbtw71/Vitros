#include "platform/Console.h"

#include <windows.h>
#include <conio.h>

#include <atomic>
#include <iostream>
#include <vector>

#include "core/Exceptions.h"

namespace {
std::atomic<bool> g_interrupt{false};
constexpr std::size_t kHardLineLimit = 65536;  // anything longer is a runaway paste

// Ctrl+C must not kill VIRTOS: we record it and let the running program decide.
BOOL WINAPI CtrlHandler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT) {
        g_interrupt = true;
        return TRUE;
    }
    return FALSE;
}

bool StdinIsConsole() {
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
}

std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), size, nullptr, nullptr);
    return out;
}

// Reads one typed line as UTF-16 and converts it to UTF-8, so names like "café" survive.
// (std::cin would get bytes in the old OEM code page instead.) Returns false if the read
// was aborted, which is what Ctrl+C does.
bool ReadConsoleLine(std::string& out, bool& tooLong) {
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    std::wstring line;
    std::vector<wchar_t> buf(512);
    tooLong = false;
    for (;;) {
        DWORD n = 0;
        if (!ReadConsoleW(in, buf.data(), static_cast<DWORD>(buf.size()), &n, nullptr) || n == 0) return false;
        bool done = buf[n - 1] == L'\n';
        // Keep reading to the end of the line even when it's too long, so the rest isn't run as a command.
        if (line.size() < kHardLineLimit)
            line.append(buf.data(), n);
        else
            tooLong = true;
        if (done) break;
    }
    while (!line.empty() && (line.back() == L'\n' || line.back() == L'\r')) line.pop_back();
    out = ToUtf8(line);
    return true;
}
}  // namespace

namespace Console {
void Init() {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCtrlHandler(nullptr, FALSE);  // undo "ignore Ctrl+C" inherited from some launchers/IDEs
    SetConsoleCtrlHandler(CtrlHandler, TRUE);
}

void Clear() {
    std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
}
void MoveCursor(int x, int y) {
    std::cout << "\x1b[" << (y + 1) << ';' << (x + 1) << 'H';
}
void ClearToEnd() {
    std::cout << "\x1b[J" << std::flush;
}
void ShowCursor(bool visible) {
    std::cout << (visible ? "\x1b[?25h" : "\x1b[?25l") << std::flush;
}

bool ReadLine(const std::string& prompt, std::string& out, std::size_t maxLen) {
    std::cout << prompt << std::flush;
    out.clear();
    g_interrupt = false;  // a stale Ctrl+C from before this prompt must not affect later programs
    bool tooLong = false;
    if (StdinIsConsole()) {
        static int consecutiveFailures = 0;
        if (!ReadConsoleLine(out, tooLong)) {
            // Ctrl+C aborted the read: cancel the line and keep running (unless the console is gone).
            if (++consecutiveFailures >= 100) return false;
            g_interrupt = false;
            out.clear();
            std::cout << '\n';
            return true;
        }
        consecutiveFailures = 0;
    } else {
        if (!std::getline(std::cin, out)) return false;  // piped input ran out
        if (!out.empty() && out.back() == '\r') out.pop_back();
    }
    // A real Ctrl+C aborts the read (handled above). If a raw ^C or Ctrl+Z still lands in the line, drop it.
    // Don't drop it just because the handler fired: a signal from elsewhere would eat the next command.
    g_interrupt = false;
    if (out.find('\x03') != std::string::npos || out.find('\x1a') != std::string::npos) {
        out.clear();
        return true;
    }
    if (tooLong || out.size() > maxLen) {
        out.clear();
        throw VirtosException("input too long (max " + std::to_string(maxLen) + " characters)");
    }
    return true;
}

bool ReadPassword(const std::string& prompt, std::string& out, std::size_t maxLen) {
    if (!StdinIsConsole()) return ReadLine(prompt, out, maxLen);  // piped input: nothing to mask

    // Read key by key so we can print '*' per character instead of the character itself.
    std::cout << prompt << std::flush;
    out.clear();
    std::wstring typed;
    bool tooLong = false;
    for (;;) {
        wint_t c = _getwch();  // wide, so non-English characters arrive intact
        if (c == L'\r' || c == L'\n') break;
        if (c == 3) {  // Ctrl+C (arrives as a key here): cancel the whole entry
            std::cout << "^C\n";
            return true;
        }
        if (c == 0 || c == 0xE0) {  // arrow/function keys send a second code: skip both
            _getwch();
            continue;
        }
        if (c == L'\b') {
            if (!typed.empty()) {
                bool pair = typed.size() >= 2 && typed.back() >= 0xDC00 && typed.back() <= 0xDFFF;
                typed.pop_back();
                if (pair) typed.pop_back();          // emoji etc. are two UTF-16 units but one star
                std::cout << "\b \b" << std::flush;  // step back, blank the star, step back
            }
            continue;
        }
        if (c < 32) continue;  // other control keys
        if (typed.size() >= maxLen) {
            tooLong = true;
            continue;
        }
        typed += static_cast<wchar_t>(c);
        if (c < 0xDC00 || c > 0xDFFF) std::cout << '*' << std::flush;  // no star for 2nd half of a pair
    }
    std::cout << '\n';
    if (tooLong) throw VirtosException("input too long (max " + std::to_string(maxLen) + " characters)");
    out = ToUtf8(typed);
    return true;
}

bool ReadNewPassword(std::string& out) {
    std::string second;
    if (!ReadPassword("New password: ", out) || !ReadPassword("Retype password: ", second)) return false;
    if (out != second) throw VirtosException("passwords do not match");
    if (out.size() < 4) throw VirtosException("password must be at least 4 characters");
    return true;
}

bool KeyPressed() {
    return _kbhit() != 0;
}
int GetKey() {
    int c = _getch();
    if (c == 3) g_interrupt = true;  // _getch reads raw, so Ctrl+C comes in as key 3, not a signal
    return c;
}
void FlushKeys() {
    while (_kbhit()) _getch();
}
bool ConsumeInterrupt() {
    return g_interrupt.exchange(false);
}
}  // namespace Console
