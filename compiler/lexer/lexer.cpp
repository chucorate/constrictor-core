#include <iostream>
#include <string>
#include <vector>
#include "tokens.hpp"
#include "lexer.hpp"


inline bool is_whitespace(const char c) {
    return c == ' ' || c == '\t';
}


inline bool is_non_digit_alphabet(const char c) {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}


inline bool is_digit(const char c) {
    return '0' <= c && c <= '9';
}


inline bool is_operation_starter(const char c) {
    return (
        c == '&' ||
        c == '|' ||
        c == '!' ||
        c == '=' ||
        c == '<' ||
        c == '>' ||
        c == '+' ||
        c == '-' ||
        c == '*' ||
        c == '/' ||
        c == ':'
    );
}


Lexer::Lexer(const std::string &src) {
    this->source = src;
    this->source_length = src.length();
}


const std::vector<Token>& Lexer::get_tokens() {
    return this->tokens;
};


std::size_t Lexer::tokenize() {
    std::size_t pos = 0;
    std::size_t new_pos;

    while (pos < this->source_length) {
        new_pos = this->read_token(pos);
    
        if (new_pos == -1) {
            std::cerr << "Invalid character '" << this->source[pos] << "' at line " << 
            this->current_position.line << ", position " << pos - current_position.line_start << ".\n";
            return -1;
        }

        pos = new_pos;
    }

    return pos;
}


void Lexer::print() {
    for (const Token &token : this->tokens) {
        std::cout << "(" << ((token.raw_text == "\n") ? "NEWLINE" : token.raw_text) << ", TokenKind: " 
        << token_kind_name(token.token_kind) << ", Line: " << 
        token.line << ", Position: " << token.offset << ")\n";
        ;
    }
}


std::string Lexer::get_substring(std::size_t start, std::size_t end) {
    return source.substr(start, end - start); 
}


Token Lexer::create_new_token(std::string word, TokenKind token_kind, std::size_t start) {
    return Token{
        word, 
        token_kind, 
        this->current_position.line, 
        start - this->current_position.line_start
    };
}


void Lexer::add_token(TokenKind token_kind, std::size_t start, std::size_t end) {
    std::string word = this->get_substring(start, end);
    Token new_token = create_new_token(word, token_kind, start);
    this->tokens.push_back(new_token);
}


void Lexer::add_identifier(std::size_t start, std::size_t end) {
    std::string word = this->get_substring(start, end);

    // Searches if the identifier is a special keyword
    auto it = keywords.find(word);
    TokenKind token_kind = it != keywords.end() ? it->second : TokenKind::Identifier;
    
    Token new_token = create_new_token(word, token_kind, start);
    this->tokens.push_back(new_token);
}


std::size_t Lexer::read_token(std::size_t &pos) {
    std::size_t current_pos = pos;

    if (is_whitespace(source[pos])) {
        while (pos < source_length && is_whitespace(source[pos])) pos++; 
        return pos;
    } 

    if (source[pos] == '\n') {
        pos++;
        this->add_token(TokenKind::Newline, current_pos, pos);

        this->current_position.line++;
        this->current_position.line_start = pos;

        return pos;
    }

    if (source[pos] == '"' || source[pos] == '\'') {
        return this->read_string(pos);
    }

    if (is_non_digit_alphabet(source[pos])) {
        while (
            (pos < source_length) &&
            (is_non_digit_alphabet(source[pos]) || is_digit(source[pos]))
        ) pos++;

        this->add_identifier(current_pos, pos);

        return pos;
    }
    
    if (is_digit(source[pos])) {
        // Get the first part of the digit before a potential '.'
        while (pos < source_length && is_digit(source[pos])) pos++;

        if (pos == source_length || (pos < source_length && source[pos] != '.')) {
            // The integer starts with a 0
            if (source[current_pos] == '0' && pos - current_pos > 1) return -1;

            this->add_token(TokenKind::Integer, current_pos, pos);
            return pos;
        }
        pos++;
        
        // No digit follows the dot
        if (pos >= source_length || !is_digit(source[pos])) return -1;

        while (pos < source_length && is_digit(source[pos])) pos++;

        this->add_token(TokenKind::Float, current_pos, pos);
        return pos;
    }

    if (is_operation_starter(source[pos])) {
        return this->read_operation(pos);
    }

    // Single character tokens
    switch (source[pos]) {
        case '(': pos++; add_token(TokenKind::LParen, current_pos, pos); break;
        case ')': pos++; add_token(TokenKind::RParen, current_pos, pos); break;
        case '[': pos++; add_token(TokenKind::LBracket, current_pos, pos); break;
        case ']': pos++; add_token(TokenKind::RBracket, current_pos, pos); break;
        case '{': pos++; add_token(TokenKind::LBrace, current_pos, pos); break;
        case '}': pos++; add_token(TokenKind::RBrace, current_pos, pos); break;
        case '.': pos++; add_token(TokenKind::Dot, current_pos, pos); break;
        case ',': pos++; add_token(TokenKind::Comma, current_pos, pos); break;
        case ';': pos++; add_token(TokenKind::Semicolon, current_pos, pos); break;
        case '@': pos++; add_token(TokenKind::Annotation, current_pos, pos); break;
        case '\\': pos++; add_token(TokenKind::Backslash, current_pos, pos); break;

        default:
            return -1;
    }
    return pos;
}


std::size_t Lexer::read_string(std::size_t &pos) {
    std::size_t current_pos = pos;
    char string_limiter = source[pos];
    pos++;

    while (pos < source_length && source[pos] != string_limiter) {
        if (source[pos] == '\n') {
            return -1;
        }
        pos++;
    } 

    // Reached EOF without closing quote
    if (pos >= source_length) return -1;

    pos++; // Includes closing quote

    this->add_token(TokenKind::String, current_pos, pos);
    return pos;
}


std::size_t Lexer::read_operation(std::size_t &pos) {
    std::size_t current_pos = pos;
    
    switch (source[pos]) {
        // Covers '==', '='
        case '=':
            pos++;

            if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::EQ, current_pos, pos);
            } else {
                this->add_token(TokenKind::Assign, current_pos, pos);
            }

            return pos;

        // Covers '!=', '!'
        case '!':
            pos++;

            if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::NEQ, current_pos, pos);
            } else {
                this->add_token(TokenKind::Not, current_pos, pos);
            }

            return pos;

        // Covers '<=', '<>', '<'
        case '<':
            pos++;

            if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::LEQ, current_pos, pos);
            } else if (pos < source_length && source[pos] == '>') {
                pos++;
                this->add_token(TokenKind::ExitCollision, current_pos, pos);
            } else {
                this->add_token(TokenKind::Less, current_pos, pos);
            }

            return pos;

        // Covers '>=', '><', '>'
        case '>':
            pos++;

            if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::GEQ, current_pos, pos);
            } else if (pos < source_length && source[pos] == '<') {
                pos++;
                this->add_token(TokenKind::EnterCollision, current_pos, pos);
            } else {
                this->add_token(TokenKind::More, current_pos, pos);
            }

            return pos;

        // Covers '++', '+'
        case '+':
            pos++;

            if (pos < source_length && source[pos] == '+') {
                pos++;
                this->add_token(TokenKind::OneIncrement, current_pos, pos);
            } else {
                this->add_token(TokenKind::Plus, current_pos, pos);
            }

            return pos;

        // Covers '--', '-'
        case '-':
            pos++;

            if (pos < source_length && source[pos] == '-') {
                pos++;
                this->add_token(TokenKind::OneDecrement, current_pos, pos);
            } else {
                this->add_token(TokenKind::Minus, current_pos, pos);
            }
            return pos;

        // Covers '**', '*'
        case '*':
            pos++;

            if (pos < source_length && source[pos] == '*') {
                pos++;
                this->add_token(TokenKind::Power, current_pos, pos);
            } else {
                this->add_token(TokenKind::Star, current_pos, pos);
            }

            return pos;

        // Covers '//', '/'
        case '/':
            pos++;

            if (pos < source_length && source[pos] == '/') {
                pos++;

                // Read the rest of the line as a comment
                while (pos < source_length && source[pos] != '\n') pos++;

                this->add_token(TokenKind::SimpleComment, current_pos, pos);
            } else {
                this->add_token(TokenKind::Slash, current_pos, pos);
            }

            return pos;

        // Covers '&&'
        // TODO: Implement &
        case '&': 
            pos++;

            if (pos < source_length && source[pos] == '&') {
                pos++;
                add_token(TokenKind::And, current_pos, pos);
            } else {
                return -1; // Bitwise AND not yet supported
            }
            
            return pos;

        // Covers '||'
        // TODO: Implement |
        case '|':
            pos++;

            if (pos < source_length && source[pos] == '|') {
                pos++;
                add_token(TokenKind::Or, current_pos, pos);
            } else {
                return -1; // Bitwise OR not yet supported
            }
            
            return pos;

        // Covers '::', ':=', ':'
        case ':':
            pos++;

            if (pos < source_length && source[pos] == ':') {
                pos++;
                this->add_token(TokenKind::Namespace, current_pos, pos);
            } else if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::Alias, current_pos, pos);
            } else {
                this->add_token(TokenKind::Colon, current_pos, pos);
            }

            return pos;

        default:
            return -1;
    }
}
