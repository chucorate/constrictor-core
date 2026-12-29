#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "compiler/source.hpp"


namespace error {


struct LexerError {
    std::string message;
    source::Span span;
};

struct ParseError {
    std::string message;
    source::Span span;
};


std::string formatMessage(const LexerError error, const SourceCode& source);
std::string formatMessage(const ParseError error, const SourceCode& source);

std::string addErrorIndicator(const std::size_t offset, const std::size_t size);


template <typename Error>
class Handler {
public:
    Handler(const SourceCode& source) : m_source(source) {}

    bool hasErrors() const {
        return m_errors.size() != 0;
    }

    void clear() {
        m_errors.clear();
    }

    void append(Error error) {
        m_errors.push_back(error);
    }

    const std::vector<Error>& getErrors() const {
        return m_errors;
    }

    void print() const {
        for (const Error& error : m_errors) {
            std::cerr << formatError(error) << std::endl;
        }
    }

private:
    const SourceCode& m_source;
    std::vector<Error> m_errors;

    std::string formatError(const Error error) const {
        auto [line, offset] = m_source.getPosition(error.span);
        auto [start, end] = error.span;

        std::string errorMessage = formatMessage(error, m_source);

        const std::size_t previousLine = std::max(std::size_t(1), line - 2);
        const std::size_t nextLine = std::min(m_source.newlinesCount(), line + 2);
        const int padding = std::to_string(nextLine).size();

        std::vector<std::string> sourceLines =
            m_source.getLines(previousLine, nextLine);

        std::size_t currentLine = previousLine;
        for (const auto& sourceLine : sourceLines) {
            errorMessage += std::format(
                "{0} |   {1}",
                format::addPadding(std::to_string(currentLine++), padding),
                sourceLine
            );

            if (currentLine == line + 1) {
                errorMessage += std::format(
                    "{0} |   {1}",
                    format::addPadding("", padding),
                    error::addErrorIndicator(offset, end - start)
                );
            }
        }

        return errorMessage;
    }
};


};  // namespace error
