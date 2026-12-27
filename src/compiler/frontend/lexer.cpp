#include "compiler/frontend/lexer.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "../../utils/format.hpp"
#include "../../utils/parsing.hpp"
#include "compiler/frontend/tokens.hpp"


Lexer::Lexer(const SourceCode& source) : m_source(source) {}


bool Lexer::tokenize() {
    m_tokens.clear();
    m_errors.clear();
    m_stringPos = 0;
    m_currentLine = 1;
    m_currentLineStartPos = 0;

    while (m_stringPos < m_source.length()) { readToken(); }

    m_tokens.push_back(createNewToken("EOF", TokenKind::EndOfFile, m_stringPos));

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


Token Lexer::createNewToken(std::string word, TokenKind tokenKind, std::size_t start) {
    return Token{word, tokenKind, m_currentLine, start - m_currentLineStartPos};
}


void Lexer::addError(std::string message, std::size_t start, std::size_t end) {
    std::string invalidToken = m_source.getSubstring(start, end);
    m_errors.push_back(
        LexerError{invalidToken, message, m_currentLine, start - m_currentLineStartPos}
    );
}


void Lexer::addToken(TokenKind tokenKind, std::size_t start, std::size_t end) {
    std::string word = m_source.getSubstring(start, end);
    Token newToken = createNewToken(word, tokenKind, start);
    m_tokens.push_back(newToken);
}


void Lexer::addIdentifier(std::size_t start, std::size_t end) {
    std::string word = m_source.getSubstring(start, end);

    // Searches if the identifier is a special keyword
    auto it = keywords.find(word);
    TokenKind tokenKind = it != keywords.end() ? it->second : TokenKind::Identifier;

    Token newToken = createNewToken(word, tokenKind, start);
    m_tokens.push_back(newToken);
}


void Lexer::readToken() {
    const char currentChar = m_source[m_stringPos];

    if (parsing::isWhitespace(currentChar)) {
        readWhitespace();
        return;
    }
    if (currentChar == '\n') {
        readNewline();
        return;
    }
    if (parsing::isQuote(currentChar)) {
        readString();
        return;
    }
    if (parsing::isNonDigitAlphabet(currentChar)) {
        readIdentifier();
        return;
    }
    if (parsing::isDigit(currentChar)) {
        readNumber();
        return;
    }
    if (parsing::isOperationStarter(currentChar)) {
        readOperation();
        return;
    }

    std::size_t currentPos = m_stringPos;

    // Single character tokens
    switch (currentChar) {
        case '(':
            m_stringPos++;
            addToken(TokenKind::LParen, currentPos, m_stringPos);
            break;
        case ')':
            m_stringPos++;
            addToken(TokenKind::RParen, currentPos, m_stringPos);
            break;
        case '[':
            m_stringPos++;
            addToken(TokenKind::LBracket, currentPos, m_stringPos);
            break;
        case ']':
            m_stringPos++;
            addToken(TokenKind::RBracket, currentPos, m_stringPos);
            break;
        case '{':
            m_stringPos++;
            addToken(TokenKind::LBrace, currentPos, m_stringPos);
            break;
        case '}':
            m_stringPos++;
            addToken(TokenKind::RBrace, currentPos, m_stringPos);
            break;
        case ',':
            m_stringPos++;
            addToken(TokenKind::Comma, currentPos, m_stringPos);
            break;
        case ';':
            m_stringPos++;
            addToken(TokenKind::Semicolon, currentPos, m_stringPos);
            break;
        case '@':
            m_stringPos++;
            addToken(TokenKind::Annotation, currentPos, m_stringPos);
            break;
        case '\\':
            m_stringPos++;
            addToken(TokenKind::Backslash, currentPos, m_stringPos);
            break;

        // Handle unknown UTF-8 characters
        // TODO: Add support for these in the far future
        default: {
            const std::size_t length =
                parsing::getCharLength(static_cast<unsigned char>(currentChar));

            m_stringPos = std::min(m_stringPos + length, m_source.length());

            addError("Unknown character found.", currentPos, m_stringPos);
            break;
        }
    }
}


void Lexer::readWhitespace() {
    while (
        m_stringPos < m_source.length() && parsing::isWhitespace(m_source[m_stringPos])
    ) {
        m_stringPos++;
    }
}


void Lexer::readNewline() {
    m_stringPos++;
    addToken(TokenKind::Newline, m_stringPos - 1, m_stringPos);

    m_currentLine++;
    m_currentLineStartPos = m_stringPos;
}


void Lexer::readIdentifier() {
    std::size_t currentPos = m_stringPos;

    while (
        (m_stringPos < m_source.length()) &&
        (parsing::isNonDigitAlphabet(m_source[m_stringPos]) ||
            parsing::isDigit(m_source[m_stringPos]))
    ) {
        m_stringPos++;
    }

    addIdentifier(currentPos, m_stringPos);
}


void Lexer::readString() {
    std::size_t currentPos = m_stringPos;
    char stringLimiter = m_source[m_stringPos];
    m_stringPos++;

    while (m_stringPos < m_source.length() && m_source[m_stringPos] != stringLimiter) {
        if (m_source[m_stringPos] == '\n') {
            addError("Unfinished string caught at newline.", currentPos, m_stringPos);
            return;
        }
        m_stringPos++;
    }

    if (m_stringPos >= m_source.length()) {
        addError("Reached EOF without closing quote.", currentPos, m_stringPos);
        return;
    };

    m_stringPos++;  // Includes closing quote

    addToken(TokenKind::String, currentPos, m_stringPos);
}


void Lexer::readNumber() {
    std::size_t currentPos = m_stringPos;

    // Get the integer part before a potential '.'
    while (m_stringPos < m_source.length() && parsing::isDigit(m_source[m_stringPos])) {
        m_stringPos++;
    }

    // TODO: Add binary & hex numbers
    const bool leadingZero =
        (m_source[currentPos] == '0' && m_stringPos - currentPos > 1);

    if (m_stringPos == m_source.length() ||
        (m_stringPos < m_source.length() && m_source[m_stringPos] != '.')) {
        if (leadingZero) {
            addError(
                "Integers cannot start with multiple digits after a leading zero.",
                currentPos,
                m_stringPos
            );
            return;
        }
        addToken(TokenKind::Integer, currentPos, m_stringPos);
        return;
    }

    m_stringPos++;

    // If two dots are present, Integer & DoubleDot tokens are produced
    if (m_stringPos < m_source.length() && m_source[m_stringPos] == '.') {
        addToken(TokenKind::Integer, currentPos, m_stringPos - 1);

        m_stringPos++;
        addToken(TokenKind::DoubleDot, m_stringPos - 2, m_stringPos);
        return;
    }

    const std::size_t decimalStart = m_stringPos;

    while (m_stringPos < m_source.length() && parsing::isDigit(m_source[m_stringPos])) {
        m_stringPos++;
    }

    if (leadingZero) {
        addError(
            "Floats cannot start with multiple digits after a leading zero.",
            currentPos,
            m_stringPos
        );
        return;
    }

    // No digit follows the dot
    if (m_stringPos == decimalStart) {
        addError("Float ends without digits after the dot.", currentPos, m_stringPos);
        return;
    }

    addToken(TokenKind::Float, currentPos, m_stringPos);
    return;
}


void Lexer::readOperation() {
    std::size_t currentPos = m_stringPos;

    switch (m_source[m_stringPos]) {
        // Covers '==', '='
        case '=':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(TokenKind::EQ, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Assign, currentPos, m_stringPos);
            }

            return;

        // Covers '!=', '!'
        case '!':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(TokenKind::NEQ, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Not, currentPos, m_stringPos);
            }

            return;

        // Covers '<=', '<>', '<'
        case '<':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(TokenKind::LEQ, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '>'
            ) {
                m_stringPos++;
                addToken(TokenKind::ExitCollision, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Less, currentPos, m_stringPos);
            }

            return;

        // Covers '>=', '><', '>'
        case '>':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(TokenKind::GEQ, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '<'
            ) {
                m_stringPos++;
                addToken(TokenKind::EnterCollision, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::More, currentPos, m_stringPos);
            }

            return;

        // Covers '++', '+', '+='
        case '+':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '+') {
                m_stringPos++;
                addToken(TokenKind::OneIncrement, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(TokenKind::AddAssign, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Plus, currentPos, m_stringPos);
            }

            return;

        // Covers '--', '-', '-=', '->'
        case '-':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '-') {
                m_stringPos++;
                addToken(TokenKind::OneDecrement, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(TokenKind::SubAssign, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '>'
            ) {
                m_stringPos++;
                addToken(TokenKind::FuncTypeDecl, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Minus, currentPos, m_stringPos);
            }
            return;

        // Covers '**', '*', '*='
        case '*':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '*') {
                m_stringPos++;
                addToken(TokenKind::Power, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(TokenKind::MulAssign, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Star, currentPos, m_stringPos);
            }

            return;

        // Covers '//', '/', '/='
        case '/':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '/') {
                m_stringPos++;

                // Read the rest of the line as a comment
                while (
                    m_stringPos < m_source.length() && m_source[m_stringPos] != '\n'
                ) {
                    m_stringPos++;
                }

                addToken(TokenKind::SimpleComment, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(TokenKind::DivAssign, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Slash, currentPos, m_stringPos);
            }

            return;

        // Covers '%', '%='
        case '%':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(TokenKind::ModAssign, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Percent, currentPos, m_stringPos);
            }

            return;

        // Covers '&&'
        // TODO: Implement &
        case '&':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '&') {
                m_stringPos++;
                addToken(TokenKind::And, currentPos, m_stringPos);
            } else {
                addError("Bitwise AND not yet supported.", currentPos, m_stringPos);
            }

            return;

        // Covers '||'
        // TODO: Implement |
        case '|':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '|') {
                m_stringPos++;
                addToken(TokenKind::Or, currentPos, m_stringPos);
            } else {
                addError("Bitwise OR not yet supported.", currentPos, m_stringPos);
            }

            return;

        // Covers '.', '..', floats without a start
        case '.':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '.') {
                m_stringPos++;
                addToken(TokenKind::DoubleDot, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() &&
                parsing::isDigit(m_source[m_stringPos])
            ) {
                while (
                    m_stringPos < m_source.length() &&
                    parsing::isDigit(m_source[m_stringPos])
                ) {
                    m_stringPos++;
                }
                addError("Floats should start with a digit.", currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Dot, currentPos, m_stringPos);
            }

            return;

        // Covers '::', ':=', ':'
        case ':':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == ':') {
                m_stringPos++;
                addToken(TokenKind::Namespace, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(TokenKind::Alias, currentPos, m_stringPos);
            } else {
                addToken(TokenKind::Colon, currentPos, m_stringPos);
            }

            return;

        default:
            // This error shouldn't really happen
            m_stringPos++;
            addError(
                "readOperation & isOperationStarter are misaligned.",
                m_stringPos - 1,
                m_stringPos
            );
            return;
    }
}
