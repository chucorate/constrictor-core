#include <iostream>
#include <string>
#include <vector>
#include "tokens.hpp"


struct Token {
    std::string raw_text;
    TokenKind token_kind;
    std::size_t line;
    std::size_t offset;
};


struct CurrentPosition {
    std::size_t line = 1;
    std::size_t line_start = 0;
};


class Lexer {
public:
    Lexer(const std::string &src);
    std::size_t tokenize();
    const std::vector<Token>& get_tokens();
    void print();

private:
    std::string source;
    std::size_t source_length;
    CurrentPosition current_position;
    std::vector<Token> tokens;

    std::string get_substring(std::size_t start, std::size_t end);
    Token create_new_token(std::string word, TokenKind token_kind, std::size_t start);
    void add_token(TokenKind token_kind, std::size_t start, std::size_t end);
    void add_identifier(std::size_t start, std::size_t end);
    std::size_t read_token(std::size_t &pos);
    std::size_t read_string(std::size_t &pos);
    std::size_t read_operation(std::size_t &pos);
};
