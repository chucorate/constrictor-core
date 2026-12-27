#include "source.hpp"

#include "../../utils/io.hpp"


Source::Source(std::string sourceCode)
    : m_sourceCode(std::move(sourceCode)), m_sourceLength(m_sourceCode.length()) {
    initialPass();
}


std::size_t Source::length() const {
    return m_sourceLength;
}

void Source::initialPass() {
    std::size_t currentPos = 0;
    std::size_t pos = 0;

    while (pos < m_sourceLength) {
        if (m_sourceCode[pos] == '\n' || pos == m_sourceLength - 1) {
            m_newlines.push_back(src::LineSpan{currentPos, pos + 1});
            currentPos = ++pos;
        } else {
            pos++;
        }
    }
}


Source Source::fromPath(const std::string& sourcePath) {
    return Source(io::getTextFile(sourcePath));
}


std::string Source::getSubstring(std::size_t start, std::size_t end) const {
    return m_sourceCode.substr(start, end - start);
}


std::string Source::getLine(std::size_t line) const {
    checkLine(line);

    auto [startPos, endPos] = m_newlines[line - 1];

    return m_sourceCode.substr(startPos, endPos - startPos);
}


std::string Source::getLines(std::size_t startLine, std::size_t endLine) const {
    checkLine(startLine);
    checkLine(endLine);

    auto startPos = m_newlines[startLine - 1].start;
    auto endPos = m_newlines[endLine - 1].end;

    return m_sourceCode.substr(startPos, endPos - startPos);
}


void Source::checkLine(std::size_t line) const {
    if (line < 1 || line > m_newlines.size()) {
        throw std::out_of_range("Line is out of range: " + std::to_string(line));
    }
}
