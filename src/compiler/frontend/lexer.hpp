#pragma once
#include <iostream>
#include <string>
#include <vector>

#include "compiler/source.hpp"
#include "errors.hpp"
#include "tokens.hpp"


class Lexer {
public:
    Lexer(const SourceCode& source);

    /// @brief Reads the source file and tokenizes it.
    /// @return Whether the process ended successfully.
    bool tokenize();

    /// @return A reference to the token handler.
    const token::Tokens& tokens() const;

    /// @return A reference to the lexer error handler.
    const error::Handler<error::LexerError>& errors() const;

private:
    const SourceCode& m_source;

    token::Tokens m_tokens;

    error::Handler<error::LexerError> m_errors;

    /// @brief Current lexing position.
    std::size_t m_stringPos;

    inline void addError(std::string message, std::size_t start, std::size_t end);
    inline void addToken(token::Kind kind, std::size_t start, std::size_t end);
    inline void addIdentifier(std::size_t start, std::size_t end);

    void readToken();
    inline void readWhitespace();
    inline void readNewline();
    inline void readIdentifier();
    inline void readString();
    inline void readNumber();
    inline void readOperation();
};
