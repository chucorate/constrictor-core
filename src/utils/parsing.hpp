#pragma once
#include <algorithm>
#include <string>


std::size_t getCharLength(unsigned char c);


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
