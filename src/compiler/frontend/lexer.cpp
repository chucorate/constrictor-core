#include "compiler/frontend/lexer.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "../../utils/parsing.hpp"
#include "compiler/frontend/tokens.hpp"


Lexer::Lexer(const std::string& source)
    : m_source(source), m_sourceLength(source.length()) {}


bool Lexer::tokenize() {
    m_tokens.clear();
    m_errors.clear();
    m_currentPosition = CurrentPosition{};

    std::size_t pos = 0;

    while (pos < m_sourceLength) { pos = readToken(pos); }

    m_tokens.push_back(createNewToken("EOF", TokenKind::EndOfFile, pos));

    return m_errors.size() == 0;
}


const std::vector<Token>& Lexer::getTokens() const {
    return m_tokens;
}


const std::vector<LexerError>& Lexer::getErrors() const {
    return m_errors;
}


void Lexer::printErrors() const {
    for (const LexerError& error : m_errors) {
        std::cerr << "Invalid token \"" << format::colorText(error.rawText, format::red)
                  << "\" at line " << format::colorText(error.srcPos.line, format::red)
                  << ", position "
                  << format::colorText(error.srcPos.byteOffset, format::red) << ": "
                  << error.message << std::endl;
    }
}


void Lexer::printTokens() const {
    for (const Token& token : m_tokens) {
        std::cout << "(Token: "
                  << format::colorText(
                         ((token.rawText == "\n") ? "\\n" : token.rawText), format::teal
                     )
                  << ", TokenKind: "
                  << format::colorText(tokenKindName(token.kind), format::teal)
                  << ", Line: " << format::colorText(token.srcPos.line, format::teal)
                  << ", Position: "
                  << format::colorText(token.srcPos.byteOffset, format::teal) << ")\n";
        ;
    }
}


std::string Lexer::getSubstring(std::size_t start, std::size_t end) {
    return m_source.substr(start, end - start);
}


Token Lexer::createNewToken(std::string word, TokenKind tokenKind, std::size_t start) {
    return Token{
        word, tokenKind, m_currentPosition.line, start - m_currentPosition.lineStart
    };
}


void Lexer::addError(std::string message, std::size_t start, std::size_t end) {
    std::string invalidToken = getSubstring(start, end);
    m_errors.push_back(
        LexerError{
            invalidToken,
            message,
            m_currentPosition.line,
            start - m_currentPosition.lineStart
        }
    );
}


void Lexer::addToken(TokenKind tokenKind, std::size_t start, std::size_t end) {
    std::string word = getSubstring(start, end);
    Token newToken = createNewToken(word, tokenKind, start);
    m_tokens.push_back(newToken);
}


void Lexer::addIdentifier(std::size_t start, std::size_t end) {
    std::string word = getSubstring(start, end);

    // Searches if the identifier is a special keyword
    auto it = keywords.find(word);
    TokenKind tokenKind = it != keywords.end() ? it->second : TokenKind::Identifier;

    Token newToken = createNewToken(word, tokenKind, start);
    m_tokens.push_back(newToken);
}


std::size_t Lexer::readToken(std::size_t& pos) {
    std::size_t currentPos = pos;

    if (parsing::isWhitespace(m_source[pos])) {
        while (pos < m_sourceLength && parsing::isWhitespace(m_source[pos])) { pos++; }
        return pos;
    }

    if (m_source[pos] == '\n') {
        pos++;
        addToken(TokenKind::Newline, currentPos, pos);

        m_currentPosition.line++;
        m_currentPosition.lineStart = pos;

        return pos;
    }

    if (m_source[pos] == '"' || m_source[pos] == '\'') { return readString(pos); }

    if (parsing::isNonDigitAlphabet(m_source[pos])) {
        while (
            (pos < m_sourceLength) && (parsing::isNonDigitAlphabet(m_source[pos]) ||
                                          parsing::isDigit(m_source[pos]))
        ) {
            pos++;
        }

        addIdentifier(currentPos, pos);

        return pos;
    }

    if (parsing::isDigit(m_source[pos])) { return readNumber(pos); }

    if (parsing::isOperationStarter(m_source[pos])) { return readOperation(pos); }

    // Single character tokens
    switch (m_source[pos]) {
        case '(':
            pos++;
            addToken(TokenKind::LParen, currentPos, pos);
            break;
        case ')':
            pos++;
            addToken(TokenKind::RParen, currentPos, pos);
            break;
        case '[':
            pos++;
            addToken(TokenKind::LBracket, currentPos, pos);
            break;
        case ']':
            pos++;
            addToken(TokenKind::RBracket, currentPos, pos);
            break;
        case '{':
            pos++;
            addToken(TokenKind::LBrace, currentPos, pos);
            break;
        case '}':
            pos++;
            addToken(TokenKind::RBrace, currentPos, pos);
            break;
        case ',':
            pos++;
            addToken(TokenKind::Comma, currentPos, pos);
            break;
        case ';':
            pos++;
            addToken(TokenKind::Semicolon, currentPos, pos);
            break;
        case '@':
            pos++;
            addToken(TokenKind::Annotation, currentPos, pos);
            break;
        case '\\':
            pos++;
            addToken(TokenKind::Backslash, currentPos, pos);
            break;

        // Handle unknown UTF-8 characters
        default: {
            const std::size_t length =
                parsing::getCharLength(static_cast<unsigned char>(m_source[pos]));

            pos = std::min(pos + length, m_sourceLength);

            addError("Unknown character found.", currentPos, pos);
            break;
        }
    }

    return pos;
}


std::size_t Lexer::readString(std::size_t& pos) {
    std::size_t currentPos = pos;
    char stringLimiter = m_source[pos];
    pos++;

    while (pos < m_sourceLength && m_source[pos] != stringLimiter) {
        if (m_source[pos] == '\n') {
            addError("Unfinished string caught at newline.", currentPos, pos);
            return pos;
        }
        pos++;
    }

    if (pos >= m_sourceLength) {
        addError("Reached EOF without closing quote.", currentPos, pos);
        return pos;
    };

    pos++;  // Includes closing quote

    addToken(TokenKind::String, currentPos, pos);
    return pos;
}


std::size_t Lexer::readNumber(std::size_t& pos) {
    std::size_t currentPos = pos;

    // Get the integer part before a potential '.'
    while (pos < m_sourceLength && parsing::isDigit(m_source[pos])) { pos++; }

    // TODO: Add binary & hex numbers
    const bool leadingZero = (m_source[currentPos] == '0' && pos - currentPos > 1);

    if (pos == m_sourceLength || (pos < m_sourceLength && m_source[pos] != '.')) {
        if (leadingZero) {
            addError(
                "Integers cannot start with multiple digits after a leading zero.",
                currentPos,
                pos
            );
            return pos;
        }
        addToken(TokenKind::Integer, currentPos, pos);
        return pos;
    }

    pos++;

    // If two dots are present, Integer & DoubleDot tokens are produced
    if (pos < m_sourceLength && m_source[pos] == '.') {
        addToken(TokenKind::Integer, currentPos, pos - 1);

        pos++;
        addToken(TokenKind::DoubleDot, pos - 2, pos);
        return pos;
    }

    const std::size_t decimalStart = pos;

    while (pos < m_sourceLength && parsing::isDigit(m_source[pos])) { pos++; }

    if (leadingZero) {
        addError(
            "Floats cannot start with multiple digits after a leading zero.",
            currentPos,
            pos
        );
        return pos;
    }

    // No digit follows the dot
    if (pos == decimalStart) {
        addError("Float ends without digits after the dot.", currentPos, pos);
        return pos;
    }

    addToken(TokenKind::Float, currentPos, pos);
    return pos;
}


std::size_t Lexer::readOperation(std::size_t& pos) {
    std::size_t currentPos = pos;

    switch (m_source[pos]) {
        // Covers '==', '='
        case '=':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::EQ, currentPos, pos);
            } else {
                addToken(TokenKind::Assign, currentPos, pos);
            }

            return pos;

        // Covers '!=', '!'
        case '!':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::NEQ, currentPos, pos);
            } else {
                addToken(TokenKind::Not, currentPos, pos);
            }

            return pos;

        // Covers '<=', '<>', '<'
        case '<':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::LEQ, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '>') {
                pos++;
                addToken(TokenKind::ExitCollision, currentPos, pos);
            } else {
                addToken(TokenKind::Less, currentPos, pos);
            }

            return pos;

        // Covers '>=', '><', '>'
        case '>':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::GEQ, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '<') {
                pos++;
                addToken(TokenKind::EnterCollision, currentPos, pos);
            } else {
                addToken(TokenKind::More, currentPos, pos);
            }

            return pos;

        // Covers '++', '+', '+='
        case '+':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '+') {
                pos++;
                addToken(TokenKind::OneIncrement, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::AddAssign, currentPos, pos);
            } else {
                addToken(TokenKind::Plus, currentPos, pos);
            }

            return pos;

        // Covers '--', '-', '-=', '->'
        case '-':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '-') {
                pos++;
                addToken(TokenKind::OneDecrement, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::SubAssign, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '>') {
                pos++;
                addToken(TokenKind::FuncTypeDecl, currentPos, pos);
            } else {
                addToken(TokenKind::Minus, currentPos, pos);
            }
            return pos;

        // Covers '**', '*', '*='
        case '*':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '*') {
                pos++;
                addToken(TokenKind::Power, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::MulAssign, currentPos, pos);
            } else {
                addToken(TokenKind::Star, currentPos, pos);
            }

            return pos;

        // Covers '//', '/', '/='
        case '/':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '/') {
                pos++;

                // Read the rest of the line as a comment
                while (pos < m_sourceLength && m_source[pos] != '\n') { pos++; }

                addToken(TokenKind::SimpleComment, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::DivAssign, currentPos, pos);
            } else {
                addToken(TokenKind::Slash, currentPos, pos);
            }

            return pos;

        // Covers '%', '%='
        case '%':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::ModAssign, currentPos, pos);
            } else {
                addToken(TokenKind::Percent, currentPos, pos);
            }

            return pos;

        // Covers '&&'
        // TODO: Implement &
        case '&':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '&') {
                pos++;
                addToken(TokenKind::And, currentPos, pos);
            } else {
                addError("Bitwise AND not yet supported.", currentPos, pos);
            }

            return pos;

        // Covers '||'
        // TODO: Implement |
        case '|':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '|') {
                pos++;
                addToken(TokenKind::Or, currentPos, pos);
            } else {
                addError("Bitwise OR not yet supported.", currentPos, pos);
            }

            return pos;

        // Covers '.', '..', floats without a start
        case '.':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == '.') {
                pos++;
                addToken(TokenKind::DoubleDot, currentPos, pos);
            } else if (pos < m_sourceLength && parsing::isDigit(m_source[pos])) {
                while (pos < m_sourceLength && parsing::isDigit(m_source[pos])) {
                    pos++;
                }
                addError("Floats should start with a digit.", currentPos, pos);
            } else {
                addToken(TokenKind::Dot, currentPos, pos);
            }

            return pos;

        // Covers '::', ':=', ':'
        case ':':
            pos++;

            if (pos < m_sourceLength && m_source[pos] == ':') {
                pos++;
                addToken(TokenKind::Namespace, currentPos, pos);
            } else if (pos < m_sourceLength && m_source[pos] == '=') {
                pos++;
                addToken(TokenKind::Alias, currentPos, pos);
            } else {
                addToken(TokenKind::Colon, currentPos, pos);
            }

            return pos;

        default:
            // This error shouldn't really happen
            std::cerr << "readOperation & isOperationStarter are misaligned."
                      << std::endl;
            return -1;
    }
}
