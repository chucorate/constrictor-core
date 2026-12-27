#include "format.hpp"


const std::string format::rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return std::format("\x1B[38;2;{0};{1};{2}m", r, g, b);
}


std::string format::addPadding(std::string string, const int padding) {
    std::size_t currentSize = string.size();

    while (currentSize < padding) {
        string += " ";
        currentSize++;
    }

    return string;
}
