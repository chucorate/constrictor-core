#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "ast.hpp"
#include "source.hpp"


namespace error {


struct LexerError {
    std::string message;
    source::Span span;
};

// TODO
struct ParseError {
    std::string message;
    ast::Span span;
};


std::string format(const LexerError error, const SourceCode& source);
std::string format(const ParseError error, const SourceCode& source);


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
        return format(error, m_source);
    }
};


};  // namespace error
