#include "Lexer.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "../../utils/Format.hpp"
#include "../../utils/Parsing.hpp"
#include "../Errors.hpp"
#include "../Source.hpp"
#include "Tokens.hpp"


Lexer::Lexer(const SourceCode& source)
    : m_source(source), m_errors(m_source), m_tokens(m_source) {}


bool Lexer::tokenize() {
    m_tokens.clear();
    m_errors.clear();
    m_stringPos = 0;

    while (m_stringPos < m_source.length()) { readToken(); }

    m_tokens.append(
        token::Token{"EOF", token::Kind::EndOfFile, m_stringPos, m_stringPos}
        // EOF should be the only token with an empty range
    );

    return !m_errors.hasErrors();
}


const token::Tokens& Lexer::tokens() const {
    return m_tokens;
}


const error::Handler& Lexer::errors() const {
    return m_errors;
}


void Lexer::addError(
    std::string errorMessage, source::Span span, error::Details details
) {
    m_errors.append(
        error::CompileError{
            .kind = error::ErrorKind::LexerError,
            .message = errorMessage,
            .errorIndicator =
                {
                    .span = span,
                    .labelKind = error::LabelKind::Error,
                    .message = std::move(details.errorIndicatorMessage),
                },
            .helpMessage = std::move(details.helpMessage),
            .helpIndicators = std::move(details.helpIndicators),
        }
    );
}


void Lexer::addToken(token::Kind kind, std::size_t start, std::size_t end) {
    token::Token newToken{m_source.getSubstring(start, end), kind, start, end};
    m_tokens.append(newToken);
}


void Lexer::addIdentifier(std::size_t start, std::size_t end) {
    const std::string word = m_source.getSubstring(start, end);

    // Searches if the identifier is a special keyword
    auto it = token::keywords.find(word);
    token::Kind kind =
        it != token::keywords.end() ? it->second : token::Kind::Identifier;

    token::Token newToken{word, kind, start, end};
    m_tokens.append(newToken);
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
            addToken(token::Kind::LParen, currentPos, m_stringPos);
            break;
        case ')':
            m_stringPos++;
            addToken(token::Kind::RParen, currentPos, m_stringPos);
            break;
        case '[':
            m_stringPos++;
            addToken(token::Kind::LBracket, currentPos, m_stringPos);
            break;
        case ']':
            m_stringPos++;
            addToken(token::Kind::RBracket, currentPos, m_stringPos);
            break;
        case '{':
            m_stringPos++;
            addToken(token::Kind::LBrace, currentPos, m_stringPos);
            break;
        case '}':
            m_stringPos++;
            addToken(token::Kind::RBrace, currentPos, m_stringPos);
            break;
        case ',':
            m_stringPos++;
            addToken(token::Kind::Comma, currentPos, m_stringPos);
            break;
        case ';':
            m_stringPos++;
            addToken(token::Kind::Semicolon, currentPos, m_stringPos);
            break;
        case '@':
            m_stringPos++;
            addToken(token::Kind::Annotation, currentPos, m_stringPos);
            break;
        case '\\':
            m_stringPos++;
            addToken(token::Kind::Backslash, currentPos, m_stringPos);
            break;

        // Handle unknown UTF-8 characters
        // TODO: Add support for these in the far future
        default: {
            const std::size_t length =
                parsing::getCharLength(static_cast<unsigned char>(currentChar));

            m_stringPos = std::min(m_stringPos + length, m_source.length());

            addError(
                "Unknown character found.",
                {currentPos, m_stringPos},
                {.helpMessage = "Non-ASCII characters aren't supported yet."}
            );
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
    addToken(token::Kind::Newline, m_stringPos - 1, m_stringPos);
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
            addError("Unfinished string caught at newline.", {currentPos, m_stringPos});
            return;
        }
        m_stringPos++;
    }

    if (m_stringPos >= m_source.length()) {
        addError("Reached EOF without closing quote.", {currentPos, m_stringPos});
        return;
    };

    m_stringPos++;  // Includes closing quote

    addToken(token::Kind::String, currentPos, m_stringPos);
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

    // TODO: Add corrected suggestions on help messages

    if (m_stringPos == m_source.length() ||
        (m_stringPos < m_source.length() && m_source[m_stringPos] != '.')) {
        if (leadingZero) {
            addError(
                "Leading zeros are not allowed in integer literals.",
                {currentPos, m_stringPos}
            );
            return;
        }
        addToken(token::Kind::Integer, currentPos, m_stringPos);
        return;
    }

    m_stringPos++;

    // If two dots are present, Integer & DoubleDot tokens are produced
    if (m_stringPos < m_source.length() && m_source[m_stringPos] == '.') {
        addToken(token::Kind::Integer, currentPos, m_stringPos - 1);

        m_stringPos++;
        addToken(token::Kind::DoubleDot, m_stringPos - 2, m_stringPos);
        return;
    }

    const std::size_t decimalStart = m_stringPos;

    while (m_stringPos < m_source.length() && parsing::isDigit(m_source[m_stringPos])) {
        m_stringPos++;
    }

    if (leadingZero) {
        addError(
            "Leading zeros are not allowed in float literals.",
            {currentPos, m_stringPos}
        );
        return;
    }

    // No digit follows the dot
    if (m_stringPos == decimalStart) {
        addError(
            "Float ends without digits after the decimal point.",
            {currentPos, m_stringPos},
            {
                .errorIndicatorMessage =
                    "There should be at least a digit after the dot.",
            }
        );
        return;
    }

    addToken(token::Kind::Float, currentPos, m_stringPos);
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
                addToken(token::Kind::EQ, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Assign, currentPos, m_stringPos);
            }

            return;

        // Covers '!=', '!'
        case '!':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(token::Kind::NEQ, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Not, currentPos, m_stringPos);
            }

            return;

        // Covers '<=', '<>', '<'
        case '<':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(token::Kind::LEQ, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '>'
            ) {
                m_stringPos++;
                addToken(token::Kind::ExitCollision, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Less, currentPos, m_stringPos);
            }

            return;

        // Covers '>=', '><', '>'
        case '>':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(token::Kind::GEQ, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '<'
            ) {
                m_stringPos++;
                addToken(token::Kind::EnterCollision, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::More, currentPos, m_stringPos);
            }

            return;

        // Covers '++', '+', '+='
        case '+':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '+') {
                m_stringPos++;
                addToken(token::Kind::OneIncrement, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(token::Kind::AddAssign, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Plus, currentPos, m_stringPos);
            }

            return;

        // Covers '--', '-', '-=', '->'
        case '-':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '-') {
                m_stringPos++;
                addToken(token::Kind::OneDecrement, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(token::Kind::SubAssign, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '>'
            ) {
                m_stringPos++;
                addToken(token::Kind::FuncTypeDecl, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Minus, currentPos, m_stringPos);
            }
            return;

        // Covers '**', '*', '*='
        case '*':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '*') {
                m_stringPos++;
                addToken(token::Kind::Power, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(token::Kind::MulAssign, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Star, currentPos, m_stringPos);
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

                addToken(token::Kind::SimpleComment, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(token::Kind::DivAssign, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Slash, currentPos, m_stringPos);
            }

            return;

        // Covers '%', '%='
        case '%':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '=') {
                m_stringPos++;
                addToken(token::Kind::ModAssign, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Percent, currentPos, m_stringPos);
            }

            return;

        // Covers '&&'
        // TODO: Implement &
        case '&':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '&') {
                m_stringPos++;
                addToken(token::Kind::And, currentPos, m_stringPos);
            } else {
                addError("Bitwise AND not yet supported.", {currentPos, m_stringPos});
            }

            return;

        // Covers '||'
        // TODO: Implement |
        case '|':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '|') {
                m_stringPos++;
                addToken(token::Kind::Or, currentPos, m_stringPos);
            } else {
                addError("Bitwise OR not yet supported.", {currentPos, m_stringPos});
            }

            return;

        // Covers '.', '..', floats without a start
        case '.':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == '.') {
                m_stringPos++;
                addToken(token::Kind::DoubleDot, currentPos, m_stringPos);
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
                addError(
                    "Floats should start with a digit.", {currentPos, m_stringPos}
                );
            } else {
                addToken(token::Kind::Dot, currentPos, m_stringPos);
            }

            return;

        // Covers '::', ':=', ':'
        case ':':
            m_stringPos++;

            if (m_stringPos < m_source.length() && m_source[m_stringPos] == ':') {
                m_stringPos++;
                addToken(token::Kind::Namespace, currentPos, m_stringPos);
            } else if (
                m_stringPos < m_source.length() && m_source[m_stringPos] == '='
            ) {
                m_stringPos++;
                addToken(token::Kind::Alias, currentPos, m_stringPos);
            } else {
                addToken(token::Kind::Colon, currentPos, m_stringPos);
            }

            return;

        default:
            // This error shouldn't really happen
            m_stringPos++;
            addError(
                "readOperation & isOperationStarter are misaligned.",
                {m_stringPos - 1, m_stringPos}
            );
            return;
    }
}
