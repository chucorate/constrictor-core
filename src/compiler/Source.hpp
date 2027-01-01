#pragma once

#include <filesystem>
#include <string>
#include <vector>


namespace fs = std::filesystem;


class SourceCode;


namespace source {

/// @brief A given position in the source file, indicated by line and
/// by an offset relative to that line.
struct Position {
    std::size_t line;
    std::size_t byteOffset;

    bool operator==(const Position&) const = default;
};

/// @brief Span of characters inside the source code, of the form [start, end).
struct Span {
    std::size_t start;
    std::size_t end;

    bool operator==(const Span&) const = default;
};


}  // namespace source


class SourceCode {
public:
    SourceCode(std::string sourceCode);
    SourceCode(std::string sourceCode, std::string sourcePath);
    static SourceCode fromPath(fs::path sourcePath);

    std::string getSubstring(std::size_t start, std::size_t end) const;
    std::string getLine(std::size_t line) const;
    std::vector<std::string> getLines(std::size_t startLine, std::size_t endLine) const;
    std::size_t length() const;
    std::size_t newlinesCount() const;

    /// @brief Gets the position of a source code span.
    /// @param span A span of source code.
    /// @return Line and offset of the span's start.
    source::Position getPosition(const source::Span& span) const;

    const char& operator[](std::size_t index) const {
        return m_sourceCode[index];
    }

private:
    const std::string m_sourceCode;
    const std::size_t m_sourceLength;
    const std::string m_sourcePath;

    /// @brief Vector that holds the span of each line, including '\\n' characters.
    std::vector<source::Span> m_newlines;
    inline void initialPass();
    inline void checkLine(std::size_t line) const;
};
