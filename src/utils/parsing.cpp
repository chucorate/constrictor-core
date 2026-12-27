#include "parsing.hpp"


std::size_t parsing::getCharLength(const unsigned char c) {
    if ((c & 0b10000000) == 0) { return 1; }
    if ((c & 0b11100000) == 0b11000000) { return 2; }
    if ((c & 0b11110000) == 0b11100000) { return 3; }
    if ((c & 0b11111000) == 0b11110000) { return 4; }
    return 1;
}
