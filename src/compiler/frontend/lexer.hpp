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
    bool tokenize();
    const std::vector<Token>& getTokens() const;
    const std::vector<LexerError>& getErrors() const;
    void print() const;
    void printErrors() const;

private:
    std::string m_source;
    std::size_t m_sourceLength;
    CurrentPosition m_currentPosition;
    std::vector<Token> m_tokens;
    std::vector<LexerError> m_errors;

    std::string getSubstring(std::size_t start, std::size_t end);
    Token createNewToken(std::string word, TokenKind tokenKind, std::size_t start);
    void addError(std::string message, std::size_t start, std::size_t end);
    void addToken(TokenKind tokenKind, std::size_t start, std::size_t end);
    void addIdentifier(std::size_t start, std::size_t end);
    std::size_t readToken(std::size_t& pos);
    std::size_t readString(std::size_t& pos);
    std::size_t readNumber(std::size_t& pos);
    std::size_t readOperation(std::size_t& pos);
};
