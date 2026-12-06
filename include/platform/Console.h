#pragma once
#include <cstddef>
#include <string>

// Platform layer: every Win32 console call lives in Console.cpp.
// Demonstrates: Abstraction (the rest of VIRTOS reads lines and keys without knowing any Win32 API).
namespace Console {
void Init();  // ANSI colors/cursor codes, UTF-8 output, Ctrl+C handler
void Clear();
void MoveCursor(int x, int y);
void ClearToEnd();
void ShowCursor(bool visible);

// Read one line. Returns false on end of input. Throws if the line exceeds maxLen.
bool ReadLine(const std::string& prompt, std::string& out, std::size_t maxLen = 1024);
// Like ReadLine, but shows '*' for each character typed.
bool ReadPassword(const std::string& prompt, std::string& out, std::size_t maxLen = 128);
// Ask twice. Returns false on end of input; throws VirtosException on mismatch or too short.
bool ReadNewPassword(std::string& out);

bool KeyPressed();  // non-blocking (_kbhit)
int GetKey();       // blocking (_getch)
void FlushKeys();
bool ConsumeInterrupt();  // true once after Ctrl+C was pressed
}  // namespace Console
