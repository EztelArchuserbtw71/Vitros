#pragma once
#include <cctype>
#include <string>

inline std::string ToLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// File contents may hold control codes (ESC...) that the terminal would obey, e.g. clear the screen or
// fake a prompt. Show them as '?'. Keeps newlines, tabs, and \r when it's part of a Windows "\r\n".
inline std::string Printable(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        bool windowsNewline = c == '\r' && i + 1 < s.size() && s[i + 1] == '\n';
        if ((c < 0x20 && c != '\n' && c != '\t' && !windowsNewline) || c == 0x7F) s[i] = '?';
    }
    return s;
}

// Windows device names (CON, NUL, COM1...) talk to hardware instead of a file, even with an extension.
inline bool IsReservedDeviceName(const std::string& stem) {
    std::string s = ToLower(stem);
    if (s == "con" || s == "prn" || s == "aux" || s == "nul") return true;
    return s.size() == 4 && (s.rfind("com", 0) == 0 || s.rfind("lpt", 0) == 0) &&
           std::isdigit(static_cast<unsigned char>(s[3]));
}
