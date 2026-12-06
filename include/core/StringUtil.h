#pragma once
#include <cctype>
#include <string>

inline std::string ToLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Windows device names (CON, NUL, COM1...) talk to hardware instead of a file, even with an extension.
inline bool IsReservedDeviceName(const std::string& stem) {
    std::string s = ToLower(stem);
    if (s == "con" || s == "prn" || s == "aux" || s == "nul") return true;
    return s.size() == 4 && (s.rfind("com", 0) == 0 || s.rfind("lpt", 0) == 0) &&
           std::isdigit(static_cast<unsigned char>(s[3]));
}
