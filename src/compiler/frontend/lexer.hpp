#pragma once
#include <iostream>
#include <string>
#include <vector>

#include "source.hpp"
#include "tokens.hpp"


// TODO: Add character offset for proper debugging


struct LexerError {
    std::string rawText;
    std::string message;
    source::Position srcPos;
};


class Lexer {
public:
    Lexer(const SourceCode& source);

    /// @brief Reads the source file and tokenizes it.
    /// @return Whether the process ended successfully.
    bool tokenize();

    /// @return The list of tokens lexed.
    const std::vector<Token>& getTokens() const;
    void printTokens() const;

    /// @return The list of errors encountered during lexing.
    const std::vector<LexerError>& getErrors() const;
    void printErrors() const;

private:
    const SourceCode& m_source;

    std::vector<Token> m_tokens;
    std::vector<LexerError> m_errors;

    /// @brief Current lexing position.
    std::size_t m_stringPos;
    /// @brief Current line being lexed.
    std::size_t m_currentLine = 1;
    /// @brief The current line's starting position.
    std::size_t m_currentLineStartPos;

    inline Token createNewToken(
        std::string word, TokenKind tokenKind, std::size_t start
    );

    void addError(std::string message, std::size_t start, std::size_t end);
    void addToken(TokenKind tokenKind, std::size_t start, std::size_t end);
    void addIdentifier(std::size_t start, std::size_t end);

    void readToken();
    inline void readWhitespace();
    inline void readNewline();
    inline void readIdentifier();
    inline void readString();
    inline void readNumber();
    inline void readOperation();
};
