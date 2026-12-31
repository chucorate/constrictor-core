
#include "errors.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "compiler/source.hpp"


const std::string error::getLabelColor(error::LabelKind labelKind) {
    switch (labelKind) {
        case error::LabelKind::Error: return format::deepRed;

        case error::LabelKind::Warn: return format::red;

        case error::LabelKind::Help: return format::teal;
    }
}


std::string error::addErrorIndicator(const std::size_t offset, const std::size_t size) {
    std::string indicatorString = "";

    for (std::size_t pos = 0; pos < offset; pos++) { indicatorString += " "; }

    for (std::size_t pos = 0; pos < size; pos++) {
        indicatorString += format::colorText("^", format::deepRed);
    }

    return indicatorString + "\n";
}


error::Handler::Handler(const SourceCode& source) : m_source(source) {}


bool error::Handler::hasErrors() const {
    return m_errors.size() != 0;
}


void error::Handler::clear() {
    m_errors.clear();
}


void error::Handler::append(error::CompileError error) {
    m_errors.push_back(error);
}


const std::vector<error::CompileError>& error::Handler::getErrors() const {
    return m_errors;
}


void error::Handler::print() const {
    for (const error::CompileError& error : m_errors) {
        std::cerr << formatError(error) << std::endl;
    }
}


std::string error::Handler::formatError(const error::CompileError& error) const {
    std::string errorMessage = formatErrorMessage(error);

    auto [line, offset] = m_source.getPosition(error.span);
    auto [start, end] = error.span;

    const std::size_t previousLine = std::max(std::size_t(1), line - 2);
    const std::size_t nextLine = std::min(m_source.newlinesCount(), line + 2);
    const int padding = std::to_string(nextLine).size();

    std::vector<std::string> sourceLines = m_source.getLines(previousLine, nextLine);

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

    errorMessage += formatHelpMessage(error);

    return errorMessage;
}


std::string error::Handler::formatErrorMessage(const error::CompileError& error) const {
    auto [line, offset] = m_source.getPosition(error.span);
    auto [start, end] = error.span;

    std::string errorNotice;

    switch (error.kind) {
        case error::ErrorKind::LexerError:
            errorNotice =
                format::colorText("LexerError", getLabelColor(error::LabelKind::Error));
            break;

        case error::ErrorKind::ParseError:
            errorNotice =
                format::colorText("ParseError", getLabelColor(error::LabelKind::Error));
            break;

        case error::ErrorKind::SemanticError:
            errorNotice = format::colorText(
                "SemanticError", getLabelColor(error::LabelKind::Error)
            );
            break;

        default: break;
    }

    std::string errorMessage = std::format(
        "{0} Invalid syntax at line {1}, position {2}: {3}\n",
        errorNotice,
        format::colorText(line, format::red),
        format::colorText(offset, format::red),
        error.message
    );

    return errorMessage;
}


std::string error::Handler::formatHelpMessage(const error::CompileError& error) const {
    return error.helpMessage.value_or("");
}