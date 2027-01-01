#include "Source.hpp"

#include <algorithm>
#include <filesystem>
#include <format>

#include "../utils/Io.hpp"


namespace fs = std::filesystem;


SourceCode::SourceCode(std::string sourceCode, std::string sourcePath)
    : m_sourceCode(std::move(sourceCode)),
      m_sourceLength(m_sourceCode.length()),
      m_sourcePath(sourcePath) {
    initialPass();
}


SourceCode::SourceCode(std::string sourceCode)
    : m_sourceCode(std::move(sourceCode)),
      m_sourceLength(m_sourceCode.length()),
      m_sourcePath("") {
    initialPass();
}


// TODO: Use more features of path
SourceCode SourceCode::fromPath(fs::path sourcePath) {
    return SourceCode{
        io::getTextFile(sourcePath.string()), sourcePath.generic_string()
    };
}


std::size_t SourceCode::length() const {
    return m_sourceLength;
}


std::size_t SourceCode::newlinesCount() const {
    return m_newlines.size();
}


void SourceCode::initialPass() {
    std::size_t currentPos = 0;
    std::size_t pos = 0;

    while (pos < m_sourceLength) {
        if (m_sourceCode[pos] == '\n' || pos == m_sourceLength - 1) {
            m_newlines.push_back(source::Span{currentPos, pos + 1});
            currentPos = ++pos;
        } else {
            pos++;
        }
    }
}


std::string SourceCode::getSubstring(std::size_t start, std::size_t end) const {
    return m_sourceCode.substr(start, end - start);
}


const std::string SourceCode::getPath() const {
    return m_sourcePath;
}


const char& SourceCode::operator[](std::size_t index) const {
    return m_sourceCode[index];
}


std::string SourceCode::getLine(std::size_t line) const {
    checkLine(line);

    auto [startPos, endPos] = m_newlines[line - 1];

    return m_sourceCode.substr(startPos, endPos - startPos);
}


std::vector<std::string> SourceCode::getLines(
    std::size_t startLine, std::size_t endLine
) const {
    const std::size_t linesCount = endLine - startLine + 1;

    std::vector<std::string> lines;
    lines.reserve(linesCount);

    for (std::size_t line = startLine; line <= endLine; line++) {
        lines.push_back(getLine(line));
    }

    return lines;
}


void SourceCode::checkLine(std::size_t line) const {
    if (line < 1 || line > m_newlines.size()) {
        throw std::out_of_range("Line is out of range: " + std::to_string(line));
    }
}


source::Position SourceCode::getPosition(const source::Span& span) const {
    auto [startPos, endPos] = span;

    if (!(startPos <= endPos && endPos <= m_sourceLength)) {
        throw std::runtime_error(
            "The given span is outside the source code global span."
        );
    }

    // EOF case
    if (startPos == endPos) { return source::Position{m_newlines.size() + 1, 0}; }

    auto it = std::find_if(
        m_newlines.begin(), m_newlines.end(), [startPos](const source::Span& span) {
            return span.start <= startPos && startPos < span.end;
        }
    );

    if (it == m_newlines.end()) {
        throw std::runtime_error(
            "The given span is outside the source code global span."
        );
    }

    const auto lineNumber = static_cast<std::size_t>(it - m_newlines.begin()) + 1;

    return source::Position{lineNumber, startPos - it->start};
}
