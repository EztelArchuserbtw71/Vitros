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
    g_interrupt = false;  // only a Ctrl+C pressed during this read should cancel it
    static int consecutiveFailures = 0;
    if (!std::getline(std::cin, out)) {
        // On a real console a failed read is Ctrl+C (or Ctrl+Z): cancel the line, keep running.
        if (StdinIsConsole() && ++consecutiveFailures < 100) {
            std::cin.clear();
            g_interrupt = false;
            out.clear();
            std::cout << '\n';
            return true;
        }
        return false;  // piped input ran out
    }
    consecutiveFailures = 0;
    // Ctrl+C while typing: either the handler fired or the console put a raw ^C (code 3) in the line.
    if (g_interrupt.exchange(false) || out.find('\x03') != std::string::npos) {
        out.clear();
        return true;
    }
    if (!out.empty() && out.back() == '\r') out.pop_back();
    if (out.size() > maxLen) {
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
    bool tooLong = false;
    for (;;) {
        int c = _getch();
        if (c == '\r' || c == '\n') break;
        if (c == 3) {  // Ctrl+C (arrives as a key here): cancel the whole entry
            out.clear();
            std::cout << "^C\n";
            return true;
        }
        if (c == 0 || c == 224) {  // arrow/function keys send a second code: skip both
            _getch();
            continue;
        }
        if (c == '\b') {
            if (!out.empty()) {
                out.pop_back();
                std::cout << "\b \b" << std::flush;  // step back, blank the star, step back
            }
            continue;
        }
        if (c < 32) continue;  // other control keys
        if (out.size() >= maxLen) {
            tooLong = true;
            continue;
        }
        out += static_cast<char>(c);
        std::cout << '*' << std::flush;
    }
    std::cout << '\n';
    if (tooLong) {
        out.clear();
        throw VirtosException("input too long (max " + std::to_string(maxLen) + " characters)");
    }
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
