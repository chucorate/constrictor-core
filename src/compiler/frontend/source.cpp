#include "source.hpp"

#include "../../utils/io.hpp"


Source::Source(std::string sourceCode)
    : m_sourceCode(std::move(sourceCode)), m_sourceLength(m_sourceCode.length()) {}


Source Source::fromPath(const std::string& sourcePath) {
    return Source(io::getTextFile(sourcePath));
}


std::string Source::getSubstring(std::size_t start, std::size_t end) const {
    return m_sourceCode.substr(start, end - start);
}


std::size_t Source::length() const {
    return m_sourceLength;
}
