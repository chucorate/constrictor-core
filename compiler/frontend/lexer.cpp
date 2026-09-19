#include <iostream>
#include <string>
#include <vector>
#include "frontend/tokens.hpp"
#include "frontend/lexer.hpp"


std::size_t utf8_character_length(unsigned char c) {
    if ((c & 0b10000000) == 0) return 1;
    if ((c & 0b11100000) == 0b11000000) return 2;
    if ((c & 0b11110000) == 0b11100000) return 3;
    if ((c & 0b11111000) == 0b11110000) return 4;
    return 1;
}


inline bool is_whitespace(const char c) {
    return c == ' ' || c == '\t' || c == '\r';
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
        c == '%' ||
        c == '.' ||
        c == ':'
    );
}


Lexer::Lexer(const std::string &src) {
    this->source = src;
    this->source_length = src.length();
}


const std::vector<Token>& Lexer::get_tokens() const {
    return this->tokens;
}


const std::vector<LexerError>& Lexer::get_errors() const {
    return this->errors;
}

void Lexer::print_errors() const {
    for (const LexerError &error : this->errors) {
        std::cerr << "Invalid token \"" << error.raw_text << "\" at line " << error.src_pos.line
        << ", position " << error.src_pos.byte_offset << ": " << error.message << std::endl;
    }
}
    

bool Lexer::tokenize() {
    this->tokens.clear();
    this->errors.clear();
    this->current_position = CurrentPosition{};

    std::size_t pos = 0;

    while (pos < this->source_length) pos = this->read_token(pos);

    this->tokens.push_back(create_new_token(
        "EOF", TokenKind::EndOfFile, pos
    ));

    return this->errors.size() == 0;
}


void Lexer::print() const {
    for (const Token &token : this->tokens) {
        std::cout << "(" << ((token.raw_text == "\n") ? "NEWLINE" : token.raw_text) << ", TokenKind: " 
        << token_kind_name(token.kind) << ", Line: " << 
        token.src_pos.line << ", Position: " << token.src_pos.byte_offset << ")\n";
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


void Lexer::add_error(std::string message, std::size_t start, std::size_t end) {
    std::string invalid_token = this->get_substring(start, end);
    this->errors.push_back(LexerError{
        invalid_token, 
        message, 
        this->current_position.line, 
        start - this->current_position.line_start
    });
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
        return this->read_number(pos);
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
        case ',': pos++; add_token(TokenKind::Comma, current_pos, pos); break;
        case ';': pos++; add_token(TokenKind::Semicolon, current_pos, pos); break;
        case '@': pos++; add_token(TokenKind::Annotation, current_pos, pos); break;
        case '\\': pos++; add_token(TokenKind::Backslash, current_pos, pos); break;

        // Handle unknown UTF-8 characters
        default: {
            const std::size_t length = utf8_character_length(
                static_cast<unsigned char>(source[pos])
            );

            pos = std::min(pos + length, source_length);
            
            add_error("Unknown character found.", current_pos, pos);
            break;
        }
    }

    return pos;
}


std::size_t Lexer::read_string(std::size_t &pos) {
    std::size_t current_pos = pos;
    char string_limiter = source[pos];
    pos++;

    while (pos < source_length && source[pos] != string_limiter) {
        if (source[pos] == '\n') {
            this->add_error("Unfinished string caught at newline.", current_pos, pos);
            return pos;
        }
        pos++;
    } 

    if (pos >= source_length) {
        this->add_error("Reached EOF without closing quote.", current_pos, pos);
        return pos;
    };

    pos++; // Includes closing quote

    this->add_token(TokenKind::String, current_pos, pos);
    return pos;
}


std::size_t Lexer::read_number(std::size_t &pos) {
    std::size_t current_pos = pos;
    
    // Get the integer part before a potential '.'
    while (pos < source_length && is_digit(source[pos])) pos++;

    // TODO: Add binary & hex numbers
    const bool leading_zero = (source[current_pos] == '0' && pos - current_pos > 1);
    
    if (pos == source_length || (pos < source_length && source[pos] != '.')) {
        if (leading_zero) {
            this->add_error(
                "Integers cannot start with multiple digits after a leading zero.",
                current_pos,
                pos
            );
            return pos;
        }
        this->add_token(TokenKind::Integer, current_pos, pos);
        return pos;
    }

    pos++;

    // If two dots are present, Integer & DoubleDot tokens are produced
    if (pos < source_length && source[pos] == '.') {
        this->add_token(TokenKind::Integer, current_pos, pos-1);

        pos++;
        this->add_token(TokenKind::DoubleDot, pos-2, pos);
        return pos;
    }

    const std::size_t decimal_start = pos;

    while (pos < source_length && is_digit(source[pos])) pos++;
    
    if (leading_zero) {
        this->add_error("Floats cannot start with multiple digits after a leading zero.", current_pos, pos);
        return pos;
    }

    // No digit follows the dot
    if (pos == decimal_start) {
        this->add_error("Float ends without digits after the dot.", current_pos, pos);
        return pos;
    }

    this->add_token(TokenKind::Float, current_pos, pos);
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

        // Covers '++', '+', '+='
        case '+':
            pos++;

            if (pos < source_length && source[pos] == '+') {
                pos++;
                this->add_token(TokenKind::OneIncrement, current_pos, pos);
            } else if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::AddAssign, current_pos, pos);
            } else {
                this->add_token(TokenKind::Plus, current_pos, pos);
            }

            return pos;

        // Covers '--', '-', '-=', '->'
        case '-':
            pos++;

            if (pos < source_length && source[pos] == '-') {
                pos++;
                this->add_token(TokenKind::OneDecrement, current_pos, pos);
            } else if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::SubAssign, current_pos, pos);
            } else if (pos < source_length && source[pos] == '>') {
                pos++;
                this->add_token(TokenKind::FuncTypeDecl, current_pos, pos);
            } else {
                this->add_token(TokenKind::Minus, current_pos, pos);
            }
            return pos;

        // Covers '**', '*', '*='
        case '*':
            pos++;

            if (pos < source_length && source[pos] == '*') {
                pos++;
                this->add_token(TokenKind::Power, current_pos, pos);
            } else if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::MulAssign, current_pos, pos);
            } else {
                this->add_token(TokenKind::Star, current_pos, pos);
            }

            return pos;

        // Covers '//', '/', '/='
        case '/':
            pos++;

            if (pos < source_length && source[pos] == '/') {
                pos++;

                // Read the rest of the line as a comment
                while (pos < source_length && source[pos] != '\n') pos++;

                this->add_token(TokenKind::SimpleComment, current_pos, pos);
            } else if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::DivAssign, current_pos, pos);
            } else {
                this->add_token(TokenKind::Slash, current_pos, pos);
            }

            return pos;

        // Covers '%', '%='
        case '%': 
            pos++; 

            if (pos < source_length && source[pos] == '=') {
                pos++;
                this->add_token(TokenKind::ModAssign, current_pos, pos);
            } else {
                add_token(TokenKind::Percent, current_pos, pos);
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
                add_error("Bitwise AND not yet supported.", current_pos, pos);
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
                add_error("Bitwise OR not yet supported.", current_pos, pos);
            }
            
            return pos;

        // Covers '.', '..', floats without a start
        case '.':
            pos++;

            if (pos < source_length && source[pos] == '.') {
                pos++;
                add_token(TokenKind::DoubleDot, current_pos, pos);
            } else if (pos < source_length && is_digit(source[pos])) {
                while (pos < source_length && is_digit(source[pos])) pos++;
                add_error("Floats should start with a digit.", current_pos, pos);
            } else {
                add_token(TokenKind::Dot, current_pos, pos);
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
            // This error shouldn't really happen
            std::cerr << "read_operation & is_operation_started are misaligned." << std::endl; 
            return -1;
    }
}
