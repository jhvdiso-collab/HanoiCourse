#pragma once

#include <algorithm>
#include <array>
#include <string>

constexpr std::size_t loginSize = 32;

inline bool validLogin(const std::string& login) {
    const char* alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
    return !login.empty() && login.size() < loginSize &&
           login.find_first_not_of(alphabet) == std::string::npos;
}

inline bool validStoredLogin(const std::array<char, loginSize>& login) {
    const char* begin = login.data();
    const char* end = begin + login.size();
    const char* terminator = std::find(begin, end, '\0');
    if (terminator == end || !validLogin(std::string(begin, terminator))) {
        return false;
    }
    for (const char* byte = terminator; byte != end; ++byte) {
        if (*byte != '\0') return false;
    }
    return true;
}
