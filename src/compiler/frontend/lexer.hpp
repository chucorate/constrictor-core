#pragma once
#include <iostream>
#include <string>
#include <vector>

#include "compiler/frontend/tokens.hpp"


// TODO: Add character offset for proper debugging


struct LexerError {
    std::string rawText;
    std::string message;
    SourcePosition srcPos;
};


struct CurrentPosition {
    std::size_t line = 1;
    std::size_t lineStart = 0;
};


class Lexer {
public:
    Lexer(const std::string& source);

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
    std::string m_source;
    std::size_t m_sourceLength;

    std::vector<Token> m_tokens;
    std::vector<LexerError> m_errors;

    std::size_t m_stringPos;
    CurrentPosition m_filePos;

    std::string getSubstring(std::size_t start, std::size_t end);
    Token createNewToken(std::string word, TokenKind tokenKind, std::size_t start);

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
