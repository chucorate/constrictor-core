#pragma once

#include <cstdint>
#include <format>
#include <string>


namespace format {

// TODO: Make this constexpr
const std::string rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return std::format("\x1B[38;2;{0};{1};{2}m", r, g, b);
}

constexpr std::string reset = "\033[0m";
inline const std::string red = rgb(245, 137, 137);
inline const std::string teal = rgb(173, 224, 200);

template <typename T>
inline std::string colorText(T text, std::string color) {
    return std::format("{0}{1}{2}", color, text, reset);
}

}  // namespace format
