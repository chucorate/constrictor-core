#pragma once
#include <string>
#include <string_view>
#include <unordered_map>


enum class TokenKind {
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


struct SourcePosition {
    std::size_t line;
    std::size_t byteOffset;
};


struct Token {
    std::string rawText;
    TokenKind kind;
    SourcePosition srcPos;
};


const std::string_view tokenKindName(TokenKind kind);


const extern std::unordered_map<std::string_view, TokenKind> keywords;
