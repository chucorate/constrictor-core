#include "compiler/frontend/tokens.hpp"

#include <format>
#include <iostream>
#include <string>
#include <vector>

#include "../../utils/format.hpp"


const std::string_view tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Identifier: return "Identifier";
        case TokenKind::Integer: return "Integer";
        case TokenKind::Float: return "Float";
        case TokenKind::String: return "String";
        case TokenKind::SimpleComment: return "SimpleComment";
        case TokenKind::Newline: return "Newline";
        case TokenKind::Namespace: return "Namespace";
        case TokenKind::EndOfFile: return "EOF";

        // Keywords
        case TokenKind::Trigger: return "Trigger";
        case TokenKind::Script: return "Script";
        case TokenKind::Function: return "Function";
        case TokenKind::On: return "On";
        case TokenKind::For: return "For";
        case TokenKind::In: return "In";
        case TokenKind::While: return "While";
        case TokenKind::If: return "If";
        case TokenKind::Else: return "Else";
        case TokenKind::Return: return "Return";
        case TokenKind::False: return "False";
        case TokenKind::True: return "True";

        // Types
        case TokenKind::FuncTypeDecl: return "FuncTypeDecl";
        case TokenKind::Ref: return "Ref";
        case TokenKind::Void: return "Void";
        case TokenKind::IntType: return "IntType";
        case TokenKind::FloatType: return "FloatType";
        case TokenKind::BoolType: return "BoolType";
        case TokenKind::StringType: return "StringType";
        case TokenKind::ListType: return "ListType";
        case TokenKind::DictType: return "DictType";
        case TokenKind::IDType: return "IDType";
        case TokenKind::GroupIDType: return "GroupIDType";
        case TokenKind::ControlIDType: return "ControlIDType";
        case TokenKind::ItemIDType: return "ItemIDType";
        case TokenKind::TimerIDType: return "TimerIDType";
        case TokenKind::BlockIDType: return "BlockIDType";

        // Operations
        case TokenKind::Plus: return "Plus";
        case TokenKind::OneIncrement: return "OneIncrement";
        case TokenKind::Minus: return "Minus";
        case TokenKind::OneDecrement: return "OneDecrement";
        case TokenKind::Star: return "Star";
        case TokenKind::Power: return "Power";
        case TokenKind::Slash: return "Slash";
        case TokenKind::Percent: return "Percent";
        case TokenKind::Assign: return "Assign";
        case TokenKind::AddAssign: return "AddAssign";
        case TokenKind::SubAssign: return "SubAssign";
        case TokenKind::MulAssign: return "MulAssign";
        case TokenKind::DivAssign: return "DivAssign";
        case TokenKind::ModAssign: return "ModAssign";
        case TokenKind::Less: return "Less";
        case TokenKind::More: return "More";
        case TokenKind::Alias: return "Alias";
        case TokenKind::EQ: return "EQ";
        case TokenKind::GEQ: return "GEQ";
        case TokenKind::LEQ: return "LEQ";
        case TokenKind::NEQ: return "NEQ";
        case TokenKind::ExitCollision: return "ExitCollision";
        case TokenKind::EnterCollision: return "EnterCollision";
        case TokenKind::And: return "And";
        case TokenKind::Or: return "Or";
        case TokenKind::Not: return "Not";
        case TokenKind::Dot: return "Dot";
        case TokenKind::DoubleDot: return "DoubleDot";

        // Single Character Tokens
        case TokenKind::LParen: return "LParen";
        case TokenKind::RParen: return "RParen";
        case TokenKind::LBrace: return "LBrace";
        case TokenKind::RBrace: return "RBrace";
        case TokenKind::LBracket: return "LBracket";
        case TokenKind::RBracket: return "RBracket";
        case TokenKind::Comma: return "Comma";
        case TokenKind::Colon: return "Colon";
        case TokenKind::Semicolon: return "Semicolon";
        case TokenKind::Annotation: return "Annotation";
        case TokenKind::Backslash: return "Backslash";
        case TokenKind::SingleQuote: return "SingleQuote";
        case TokenKind::DoubleQuote: return "DoubleQuote";
    }

    return "Unknown";
}


const std::unordered_map<std::string_view, TokenKind> keywords = {
    {"trigger", TokenKind::Trigger},
    {"script", TokenKind::Script},
    {"function", TokenKind::Function},

    {"on", TokenKind::On},
    {"for", TokenKind::For},
    {"in", TokenKind::In},
    {"while", TokenKind::While},
    {"if", TokenKind::If},
    {"else", TokenKind::Else},
    {"return", TokenKind::Return},

    {"false", TokenKind::False},
    {"true", TokenKind::True},

    {"ref", TokenKind::Ref},
    {"void", TokenKind::Void},
    {"int", TokenKind::IntType},
    {"float", TokenKind::FloatType},
    {"bool", TokenKind::BoolType},
    {"str", TokenKind::StringType},
    {"list", TokenKind::ListType},
    {"dict", TokenKind::DictType},
    {"ID", TokenKind::IDType},
    {"GroupID", TokenKind::GroupIDType},
    {"ControlID", TokenKind::ControlIDType},
    {"ItemID", TokenKind::ItemIDType},
    {"TimerID", TokenKind::TimerIDType},
    {"BlockID", TokenKind::BlockIDType},
};


const std::string Token::format() const {
    return std::format(
        "(Token: {0}, TokenKind: {1}, Line: {2}, Position: {3})",
        format::colorText(((rawText == "\n") ? "\\n" : rawText), format::teal),
        format::colorText(tokenKindName(kind), format::teal),
        format::colorText(srcPos.line, format::teal),
        format::colorText(srcPos.byteOffset, format::teal)
    );
}
