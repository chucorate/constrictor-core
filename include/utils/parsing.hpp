#pragma once
#include <algorithm>
#include <string>


std::size_t getCharLength(unsigned char c) {
    if ((c & 0b10000000) == 0) return 1;
    if ((c & 0b11100000) == 0b11000000) return 2;
    if ((c & 0b11110000) == 0b11100000) return 3;
    if ((c & 0b11111000) == 0b11110000) return 4;
    return 1;
}


inline bool isWhitespace(const char c) {
    return c == ' ' || c == '\t' || c == '\r';
}


inline bool isNonDigitAlphabet(const char c) {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}


inline bool isDigit(const char c) {
    return '0' <= c && c <= '9';
}


inline bool isOperationStarter(const char c) {
    return (
        c == '&' ||
        c == '|' ||
        c == '!' ||
        c == '=' ||
        c == '<' ||
        c == '>' ||
        c == '+' ||
        c == '-' ||
        c == '*' ||
        c == '/' ||
        c == '%' ||
        c == '.' ||
        c == ':'
    );
}


struct IDPos {
    std::size_t start;
    std::size_t end;
};
