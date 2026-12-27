#pragma once

#include <string>

#include "source.hpp"


namespace error {


struct LexerError {
    std::string message;
    source::Span span;
};


std::string format(const LexerError error, const SourceCode& source);


std::string addErrorIndicator(const std::size_t offset, const std::size_t size);


};  // namespace error
