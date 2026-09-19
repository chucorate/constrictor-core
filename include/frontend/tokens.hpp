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


struct SourcePosition{
    std::size_t line;
    std::size_t byte_offset;
};


struct Token {
    std::string raw_text;
    TokenKind kind;
    SourcePosition src_pos;
};


const std::string_view token_kind_name(TokenKind kind);


const extern std::unordered_map<std::string_view, TokenKind> keywords;
