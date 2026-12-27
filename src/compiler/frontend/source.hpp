#pragma once

#include <string>
#include <vector>


namespace src {

/// @brief A given position in the source file, indicated by line and
/// by an offset relative to that line.
struct Position {
    std::size_t line;
    std::size_t byteOffset;
};

/// @brief Span of characters inside the source code, of the form [start, end).
struct LineSpan {
    std::size_t start;
    std::size_t end;
};


}  // namespace src


class Source {
public:
    Source(std::string sourceCode);
    static Source fromPath(const std::string& sourcePath);

    std::string getSubstring(std::size_t start, std::size_t end) const;
    std::string getLine(std::size_t line) const;
    std::string getLines(std::size_t startLine, std::size_t endLine) const;
    std::size_t length() const;

    const char& operator[](std::size_t index) const {
        return m_sourceCode[index];
    }

private:
    const std::string m_sourceCode;
    const std::size_t m_sourceLength;

    /// @brief Vector that holds the span of each line, including '\\n' characters.
    std::vector<src::LineSpan> m_newlines;
    inline void initialPass();
    inline void checkLine(std::size_t line) const;
};
