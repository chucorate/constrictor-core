#pragma once

#include <string>

namespace src {

/// @brief A given position in the source file, indicated by line and
/// by an offset relative to that line.
struct Position {
    std::size_t line;
    std::size_t byteOffset;
};

}  // namespace src


class Source {
public:
    Source(std::string sourceCode);
    static Source fromPath(const std::string& sourcePath);

    std::string getSubstring(std::size_t start, std::size_t end) const;

    std::size_t length() const;
    const char& operator[](std::size_t index) const {
        return m_sourceCode[index];
    }

private:
    const std::string m_sourceCode;
    const std::size_t m_sourceLength;
};
