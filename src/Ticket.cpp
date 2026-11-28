#include "Ticket.h"

#include <cstdio>
#include <cctype>

std::string formatTime(int m) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", (m / 60) % 100, m % 60);
    return buf;
}

bool parseTime(const std::string& text, int& out) {
    int h = 0, m = 0;
    size_t colon = text.find(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 >= text.size()) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i != colon && !std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    h = std::stoi(text.substr(0, colon));
    m = std::stoi(text.substr(colon + 1));
    if (h > 23 || m > 59) return false;
    out = h * 60 + m;
    return true;
}
