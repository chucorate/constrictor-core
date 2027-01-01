#pragma once

#include <cstddef>


namespace parsing {

/// @brief Checks how many bytes the character takes.
///
/// Used to handle non-ASCII characters.
/// @param c
/// @return Number of bytes of the character.
std::size_t getCharLength(const unsigned char c);


/// @param c
/// @return Whether the character is in [\s\t\r].
inline bool isWhitespace(const char c) {
    return c == ' ' || c == '\t' || c == '\r';
}


/// @param c
/// @return Whether the character is in [A-Za-z_].
inline bool isNonDigitAlphabet(const char c) {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}


/// @param c
/// @return Whether the character is in [0-9].
inline bool isDigit(const char c) {
    return '0' <= c && c <= '9';
}


/// @param c
/// @return Whether the character is in ["\'].
inline bool isQuote(const char c) {
    return c == '"' || c == '\'';
}


/// @param c
/// @return Whether the character is in [+-*/%&|!=<>.:].
inline bool isOperationStarter(const char c) {
    return (
        c == '&' || c == '|' || c == '!' || c == '=' || c == '<' || c == '>' ||
        c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '.' || c == ':'
    );
}


struct IDPos {
    std::size_t start;
    std::size_t end;
};

}  // namespace parsing
