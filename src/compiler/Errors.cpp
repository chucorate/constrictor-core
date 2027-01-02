
#include "Errors.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

#include "../utils/Format.hpp"
#include "Source.hpp"


const std::string error::getLabelColor(error::LabelKind labelKind) {
    switch (labelKind) {
        case error::LabelKind::Error: return format::deepRed;

        case error::LabelKind::Warn: return format::red;

        case error::LabelKind::Help: return format::teal;
    }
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

    const auto& errorSpan = error.errorIndicator.span;

    auto [line, offset] = m_source.getPosition(errorSpan);
    auto [start, end] = errorSpan;

    constexpr std::size_t lineSpan = 2;  // Might make this a variable in the future

    const std::size_t previousLine =
        line <= lineSpan ? std::size_t(1) : line - lineSpan;
    const std::size_t nextLine = std::min(m_source.newlinesCount(), line + lineSpan);

    const int padding = std::to_string(nextLine).size();

    std::vector<std::string> sourceLines = m_source.getLines(previousLine, nextLine);

    std::size_t currentLine = previousLine;
    // TODO: Allow multiple indicators for helpIndicators
    for (const auto& sourceLine : sourceLines) {
        errorMessage += addNewline(
            format::addPadding(std::to_string(currentLine++), padding), sourceLine
        );

        if (currentLine == line + 1) {
            errorMessage += addNewline(
                format::addPadding("", padding), addIndicator(error.errorIndicator)
            );
        }
    }

    errorMessage += formatHelpMessage(error);

    return errorMessage;
}


std::string error::Handler::formatErrorMessage(const error::CompileError& error) const {
    const auto& errorSpan = error.errorIndicator.span;

    auto [line, offset] = m_source.getPosition(errorSpan);
    auto [start, end] = errorSpan;

    std::string errorNotice;

    switch (error.kind) {
        case error::ErrorKind::LexerError:
            errorNotice = format::colorText(
                "LexerError:", getLabelColor(error::LabelKind::Error)
            );
            break;

        case error::ErrorKind::ParseError:
            errorNotice = format::colorText(
                "ParseError:", getLabelColor(error::LabelKind::Error)
            );
            break;

        case error::ErrorKind::SemanticError:
            errorNotice = format::colorText(
                "SemanticError:", getLabelColor(error::LabelKind::Error)
            );
            break;

        default: break;
    }

    std::string fileLocation =
        std::format("Source: {0}:{1}:{2}", m_source.getPath(), line, offset);

    std::string errorMessage = std::format(
        "{0} {1}\n{2}\n",
        errorNotice,
        error.message,
        format::colorText(fileLocation, format::teal)
    );

    return errorMessage;
}


std::string error::Handler::formatHelpMessage(const error::CompileError& error) const {
    if (!error.helpMessage.has_value()) { return ""; }

    return std::format(
        "{0} {1}\n", format::colorText("Help:", format::teal), error.helpMessage.value()
    );
}


std::string error::Handler::addIndicator(const error::Indicator indicator) const {
    auto [line, offset] = m_source.getPosition(indicator.span);
    auto [start, end] = indicator.span;
    const std::size_t size = end - start;

    std::string indicatorString = "";

    for (std::size_t pos = 0; pos < offset; pos++) { indicatorString += " "; }
    for (std::size_t pos = 0; pos < size; pos++) { indicatorString += "^"; }

    if (indicator.message.has_value()) {
        indicatorString += " " + indicator.message.value();
    }

    indicatorString =
        format::colorText(indicatorString, error::getLabelColor(indicator.labelKind));

    return indicatorString + "\n";
}


std::string error::Handler::addNewline(
    const std::string prefix, const std::string& line
) {
    return format::colorText(std::format("{0} |   ", prefix), format::teal) + line +
           (line.ends_with('\n') ? "" : "\n");
}
