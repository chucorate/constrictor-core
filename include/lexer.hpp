#include <iostream>
#include <string>
#include <vector>
#include "tokens.hpp"


// TODO: Add character offset for proper debugging

struct Token {
    std::string raw_text;
    TokenKind token_kind;
    std::size_t line;
    std::size_t byte_offset;
};


struct LexerError {
    std::string raw_text;
    std::string message;
    std::size_t line;
    std::size_t byte_offset;
};


struct CurrentPosition {
    std::size_t line = 1;
    std::size_t line_start = 0;
};


class Lexer {
public:
    Lexer(const std::string &src);
    bool tokenize();
    const std::vector<Token>& get_tokens() const;
    const std::vector<LexerError>& get_errors() const;
    void print() const;
    void print_errors() const;

private:
    std::string source;
    std::size_t source_length;
    CurrentPosition current_position;
    std::vector<Token> tokens;
    std::vector<LexerError> errors;

    std::string get_substring(std::size_t start, std::size_t end);
    Token create_new_token(std::string word, TokenKind token_kind, std::size_t start);
    void add_error(std::string message, std::size_t start, std::size_t end);
    void add_token(TokenKind token_kind, std::size_t start, std::size_t end);
    void add_identifier(std::size_t start, std::size_t end);
    std::size_t read_token(std::size_t &pos);
    std::size_t read_string(std::size_t &pos);
    std::size_t read_number(std::size_t &pos);
    std::size_t read_operation(std::size_t &pos);
};
