#pragma once

#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "../Source.hpp"


namespace token {

enum class Kind {
    // Basics
    Identifier,
    Integer,
    Float,
    String,
    SimpleComment,
    Newline,
    Namespace,
    EndOfFile,

    // Keywords
    Trigger,
    Script,
    Function,
    On,
    For,
    In,
    While,
    If,
    Else,
    Return,
    False,
    True,

    // Types
    FuncTypeDecl,
    Ref,
    Void,
    IntType,
    FloatType,
    BoolType,
    StringType,
    ListType,
    DictType,
    IDType,
    GroupIDType,
    ControlIDType,
    ItemIDType,
    TimerIDType,
    BlockIDType,

    // Operations
    Plus,
    OneIncrement,
    Minus,
    OneDecrement,
    Star,
    Power,
    Slash,
    Percent,
    Assign,
    AddAssign,
    SubAssign,
    MulAssign,
    DivAssign,
    ModAssign,
    Less,
    More,
    Alias,
    EQ,
    GEQ,
    LEQ,
    NEQ,
    ExitCollision,
    EnterCollision,
    And,
    Or,
    Not,
    Dot,
    DoubleDot,

    // Single Character Tokens
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Comma,
    Colon,
    Semicolon,
    Annotation,
    Backslash,
    SingleQuote,
    DoubleQuote
};


struct Token {
    std::string content;
    Kind kind;
    source::Span span;

    const std::string format(const SourceCode& source) const;
};


struct Span {
    std::size_t startToken;
    std::size_t endToken;
};


const std::string_view kindName(Kind kind);
const std::string_view kindCategory(Kind kind);


const extern std::unordered_map<std::string_view, Kind> keywords;


class Tokens {
public:
    Tokens(const SourceCode& source);
    void append(const Token& token);
    void clear();
    void print() const;
    const token::Token& operator[](std::size_t index) const;
    std::size_t size() const;
    std::size_t getEofOcurrences() const;
    const token::Token& getLast() const;

private:
    const SourceCode& m_source;
    std::vector<Token> m_tokens;
};

}  // namespace token
