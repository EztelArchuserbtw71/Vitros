#include "platform/Console.h"

#include <windows.h>
#include <conio.h>

#include <atomic>
#include <iostream>

#include "core/Exceptions.h"

namespace {
std::atomic<bool> g_interrupt{false};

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

// Restores the console input mode even if reading throws.
class EchoOff {
public:
    EchoOff() : handle(GetStdHandle(STD_INPUT_HANDLE)) {
        active = GetConsoleMode(handle, &saved) != 0;
        if (active) SetConsoleMode(handle, saved & ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
    }
    ~EchoOff() {
        if (active) SetConsoleMode(handle, saved);
    }
    EchoOff(const EchoOff&) = delete;
    EchoOff& operator=(const EchoOff&) = delete;

private:
    HANDLE handle;
    DWORD saved = 0;
    bool active = false;
};
}  // namespace

namespace Console {
void Init() {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8);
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
    if (!std::getline(std::cin, out)) {
        // On a real console a failed read is Ctrl+C (or Ctrl+Z): cancel the line, keep running.
        static int consecutiveFailures = 0;
        if (StdinIsConsole() && ++consecutiveFailures < 100) {
            std::cin.clear();
            g_interrupt = false;
            out.clear();
            std::cout << '\n';
            return true;
        }
        return false;  // piped input ran out
    }
    if (!out.empty() && out.back() == '\r') out.pop_back();
    if (out.size() > maxLen) {
        out.clear();
        throw VirtosException("input too long (max " + std::to_string(maxLen) + " characters)");
    }
    return true;
}

bool ReadPassword(const std::string& prompt, std::string& out, std::size_t maxLen) {
    bool ok;
    {
        EchoOff guard;
        ok = ReadLine(prompt, out, maxLen);
    }
    if (StdinIsConsole()) std::cout << '\n';  // the Enter key was not echoed
    return ok;
}

std::string ReadNewPassword() {
    std::string first, second;
    if (!ReadPassword("New password: ", first) || !ReadPassword("Retype password: ", second))
        throw VirtosException("input ended");
    if (first != second) throw VirtosException("passwords do not match");
    if (first.size() < 4) throw VirtosException("password must be at least 4 characters");
    return first;
}

bool KeyPressed() {
    return _kbhit() != 0;
}
int GetKey() {
    return _getch();
}
void FlushKeys() {
    while (_kbhit()) _getch();
}
bool ConsumeInterrupt() {
    return g_interrupt.exchange(false);
}
}  // namespace Console
