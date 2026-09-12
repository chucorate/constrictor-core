#pragma once
#include <unordered_map>
#include <string_view>


enum class TokenKind {
    // Basics
    Identifier,
    Integer,
    Float,
    String,
    SimpleComment,
    Newline,
    Namespace,

    // Keywords
    Trigger,
    Script,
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
    Void,
    IntType,
    FloatType,
    BoolType,
    StringType,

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

    // Single Character Tokens
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Dot,
    Comma,
    Colon,
    Semicolon,
    Annotation,
    Backslash,
    SingleQuote,
    DoubleQuote
};


const std::string_view token_kind_name(TokenKind kind);


const extern std::unordered_map<std::string_view, TokenKind> keywords;
