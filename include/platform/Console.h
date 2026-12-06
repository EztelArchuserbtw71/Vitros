#pragma once
#include <cstddef>
#include <string>

// Platform layer: every Win32 console call lives in Console.cpp.
namespace Console {
void Init();  // ANSI colors/cursor codes, UTF-8 output, Ctrl+C handler
void Clear();
void MoveCursor(int x, int y);
void ClearToEnd();
void ShowCursor(bool visible);

// Read one line. Returns false on end of input. Throws if the line exceeds maxLen.
bool ReadLine(const std::string& prompt, std::string& out, std::size_t maxLen = 1024);
// Same as ReadLine with echo turned off.
bool ReadPassword(const std::string& prompt, std::string& out, std::size_t maxLen = 128);
// Ask twice; throws VirtosException on mismatch, bad length or end of input.
std::string ReadNewPassword();

bool KeyPressed();   // non-blocking (_kbhit)
int GetKey();        // blocking (_getch)
void FlushKeys();
bool ConsumeInterrupt();  // true once after Ctrl+C was pressed
}  // namespace Console
