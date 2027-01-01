#include "Format.hpp"

#include <regex>


const std::string format::rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return std::format("\033[38;2;{0};{1};{2}m", r, g, b);
}


std::string format::addPadding(std::string string, const int padding) {
    std::size_t currentSize = string.size();

    while (currentSize < padding) {
        string += " ";
        currentSize++;
    }

    return string;
}


std::string format::removeColors(std::string string) {
    static std::regex pattern{"\033\\[[0-9;]*m"};

    return std::regex_replace(string, pattern, "");
}
