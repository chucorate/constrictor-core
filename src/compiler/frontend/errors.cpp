
#include "errors.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "compiler/source.hpp"


std::string error::addErrorIndicator(const std::size_t offset, const std::size_t size) {
    std::string indicatorString = "";

    for (std::size_t pos = 0; pos < offset; pos++) { indicatorString += " "; }

    for (std::size_t pos = 0; pos < size; pos++) {
        indicatorString += format::colorText("^", format::deepRed);
    }

    return indicatorString + "\n";
}


std::string error::formatMessage(
    const error::LexerError error, const SourceCode& source
) {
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

    return errorMessage;
}


std::string error::formatMessage(
    const error::ParseError error, const SourceCode& source
) {
    auto [line, offset] = source.getPosition(error.span);
    auto [start, end] = error.span;

    std::string errorMessage = std::format(
        "{0} Invalid syntax at line {1}, position {2}: {3}\n",
        format::colorText("ParseError", format::deepRed),
        format::colorText(line, format::red),
        format::colorText(offset, format::red),
        error.message
    );

    return errorMessage;
}
