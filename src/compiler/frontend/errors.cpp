
#include "errors.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "source.hpp"


std::string error::format(const error::LexerError error, const SourceCode& source) {
    auto [line, offset] = source.getPosition(error.span);
    auto [start, end] = error.span;

    std::string errorMessage = std::format(
        "{0} Invalid token \"{1}\" at line {2}, position {3}: {4}\n",
        format::colorText("LexerError", format::deepRed),
        format::colorText(source.getSubstring(start, end), format::red),
        format::colorText(line, format::red),
        format::colorText(offset, format::red),
        error.message
    );

    const std::size_t previousLine = std::max(std::size_t(1), line - 2);
    const std::size_t nextLine = std::min(source.newlinesCount(), line + 2);
    const int padding = std::to_string(nextLine).size();

    std::vector<std::string> sourceLines = source.getLines(previousLine, nextLine);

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


std::string error::addErrorIndicator(const std::size_t offset, const std::size_t size) {
    std::string indicatorString = "";

    for (std::size_t pos = 0; pos < offset; pos++) { indicatorString += " "; }

    for (std::size_t pos = 0; pos < size; pos++) {
        indicatorString += format::colorText("^", format::deepRed);
    }

    return indicatorString + "\n";
}
