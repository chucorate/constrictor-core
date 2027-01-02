#include "Tokens.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <string>
#include <vector>

#include "../../utils/Format.hpp"
#include "../Source.hpp"


const std::string_view token::kindName(token::Kind kind) {
    switch (kind) {
        case token::Kind::Identifier: return "Identifier";
        case token::Kind::Integer: return "Integer";
        case token::Kind::Float: return "Float";
        case token::Kind::String: return "String";
        case token::Kind::SimpleComment: return "SimpleComment";
        case token::Kind::Newline: return "Newline";
        case token::Kind::Namespace: return "Namespace";
        case token::Kind::EndOfFile: return "EOF";

        // Keywords
        case token::Kind::Trigger: return "Trigger";
        case token::Kind::Script: return "Script";
        case token::Kind::Function: return "Function";
        case token::Kind::On: return "On";
        case token::Kind::For: return "For";
        case token::Kind::In: return "In";
        case token::Kind::While: return "While";
        case token::Kind::If: return "If";
        case token::Kind::Else: return "Else";
        case token::Kind::Return: return "Return";
        case token::Kind::False: return "False";
        case token::Kind::True: return "True";

        // Types
        case token::Kind::FuncTypeDecl: return "FuncTypeDecl";
        case token::Kind::Ref: return "Ref";
        case token::Kind::Void: return "Void";
        case token::Kind::IntType: return "IntType";
        case token::Kind::FloatType: return "FloatType";
        case token::Kind::BoolType: return "BoolType";
        case token::Kind::StringType: return "StringType";
        case token::Kind::ListType: return "ListType";
        case token::Kind::DictType: return "DictType";
        case token::Kind::IDType: return "IDType";
        case token::Kind::GroupIDType: return "GroupIDType";
        case token::Kind::ControlIDType: return "ControlIDType";
        case token::Kind::ItemIDType: return "ItemIDType";
        case token::Kind::TimerIDType: return "TimerIDType";
        case token::Kind::BlockIDType: return "BlockIDType";

        // Operations
        case token::Kind::Plus: return "Plus";
        case token::Kind::OneIncrement: return "OneIncrement";
        case token::Kind::Minus: return "Minus";
        case token::Kind::OneDecrement: return "OneDecrement";
        case token::Kind::Star: return "Star";
        case token::Kind::Power: return "Power";
        case token::Kind::Slash: return "Slash";
        case token::Kind::Percent: return "Percent";
        case token::Kind::Assign: return "Assign";
        case token::Kind::AddAssign: return "AddAssign";
        case token::Kind::SubAssign: return "SubAssign";
        case token::Kind::MulAssign: return "MulAssign";
        case token::Kind::DivAssign: return "DivAssign";
        case token::Kind::ModAssign: return "ModAssign";
        case token::Kind::Less: return "Less";
        case token::Kind::More: return "More";
        case token::Kind::Alias: return "Alias";
        case token::Kind::EQ: return "EQ";
        case token::Kind::GEQ: return "GEQ";
        case token::Kind::LEQ: return "LEQ";
        case token::Kind::NEQ: return "NEQ";
        case token::Kind::ExitCollision: return "ExitCollision";
        case token::Kind::EnterCollision: return "EnterCollision";
        case token::Kind::And: return "And";
        case token::Kind::Or: return "Or";
        case token::Kind::Not: return "Not";
        case token::Kind::Dot: return "Dot";
        case token::Kind::DoubleDot: return "DoubleDot";

        // Single Character Tokens
        case token::Kind::LParen: return "LParen";
        case token::Kind::RParen: return "RParen";
        case token::Kind::LBrace: return "LBrace";
        case token::Kind::RBrace: return "RBrace";
        case token::Kind::LBracket: return "LBracket";
        case token::Kind::RBracket: return "RBracket";
        case token::Kind::Comma: return "Comma";
        case token::Kind::Colon: return "Colon";
        case token::Kind::Semicolon: return "Semicolon";
        case token::Kind::Annotation: return "Annotation";
        case token::Kind::Backslash: return "Backslash";
        case token::Kind::SingleQuote: return "SingleQuote";
        case token::Kind::DoubleQuote: return "DoubleQuote";
    }

    return "Unknown";
}


const std::string_view token::kindCategory(token::Kind kind) {
    switch (kind) {
        case token::Kind::Identifier: return "identifier";
        case token::Kind::SimpleComment: return "comment";
        case token::Kind::Newline: return "end of line";
        case token::Kind::EndOfFile: return "end of file";

        case token::Kind::Integer:
        case token::Kind::Float:
        case token::Kind::String:
        case token::Kind::False:
        case token::Kind::True: return "literal";

        case token::Kind::Trigger:
        case token::Kind::Script:
        case token::Kind::Function:
        case token::Kind::On:
        case token::Kind::For:
        case token::Kind::In:
        case token::Kind::While:
        case token::Kind::If:
        case token::Kind::Else:
        case token::Kind::Return:
        case token::Kind::Ref: return "keyword";

        case token::Kind::Void:
        case token::Kind::IntType:
        case token::Kind::FloatType:
        case token::Kind::BoolType:
        case token::Kind::StringType:
        case token::Kind::ListType:
        case token::Kind::DictType:
        case token::Kind::IDType:
        case token::Kind::GroupIDType:
        case token::Kind::ControlIDType:
        case token::Kind::ItemIDType:
        case token::Kind::TimerIDType:
        case token::Kind::BlockIDType: return "type";

        case token::Kind::Plus:
        case token::Kind::OneIncrement:
        case token::Kind::Minus:
        case token::Kind::OneDecrement:
        case token::Kind::Star:
        case token::Kind::Power:
        case token::Kind::Slash:
        case token::Kind::Percent:
        case token::Kind::Assign:
        case token::Kind::AddAssign:
        case token::Kind::SubAssign:
        case token::Kind::MulAssign:
        case token::Kind::DivAssign:
        case token::Kind::ModAssign:
        case token::Kind::Less:
        case token::Kind::More:
        case token::Kind::Alias:
        case token::Kind::EQ:
        case token::Kind::GEQ:
        case token::Kind::LEQ:
        case token::Kind::NEQ:
        case token::Kind::ExitCollision:
        case token::Kind::EnterCollision:
        case token::Kind::And:
        case token::Kind::Or:
        case token::Kind::Not:
        case token::Kind::Dot:
        case token::Kind::DoubleDot: return "operator";

        case token::Kind::Namespace:
        case token::Kind::FuncTypeDecl:
        case token::Kind::LParen:
        case token::Kind::RParen:
        case token::Kind::LBrace:
        case token::Kind::RBrace:
        case token::Kind::LBracket:
        case token::Kind::RBracket:
        case token::Kind::Comma:
        case token::Kind::Colon:
        case token::Kind::Semicolon:
        case token::Kind::Annotation:
        case token::Kind::Backslash:
        case token::Kind::SingleQuote:
        case token::Kind::DoubleQuote: return "symbol";
    }

    return "unknown token";
}


const std::unordered_map<std::string_view, token::Kind> token::keywords = {
    {"trigger", token::Kind::Trigger},
    {"script", token::Kind::Script},
    {"function", token::Kind::Function},

    {"on", token::Kind::On},
    {"for", token::Kind::For},
    {"in", token::Kind::In},
    {"while", token::Kind::While},
    {"if", token::Kind::If},
    {"else", token::Kind::Else},
    {"return", token::Kind::Return},

    {"false", token::Kind::False},
    {"true", token::Kind::True},

    {"ref", token::Kind::Ref},
    {"void", token::Kind::Void},
    {"int", token::Kind::IntType},
    {"float", token::Kind::FloatType},
    {"bool", token::Kind::BoolType},
    {"str", token::Kind::StringType},
    {"list", token::Kind::ListType},
    {"dict", token::Kind::DictType},
    {"ID", token::Kind::IDType},
    {"GroupID", token::Kind::GroupIDType},
    {"ControlID", token::Kind::ControlIDType},
    {"ItemID", token::Kind::ItemIDType},
    {"TimerID", token::Kind::TimerIDType},
    {"BlockID", token::Kind::BlockIDType},
};


const std::string token::Token::format(const SourceCode& source) const {
    source::Position position = source.getPosition(span);

    return std::format(
        "(Token: {0}, Kind: {1}, Line: {2}, Position: {3})",
        format::colorText(((content == "\n") ? "\\n" : content), format::teal),
        format::colorText(token::kindName(kind), format::teal),
        format::colorText(position.line, format::teal),
        format::colorText(position.byteOffset, format::teal)
    );
}


token::Tokens::Tokens(const SourceCode& source) : m_source(source) {}


void token::Tokens::append(const token::Token& token) {
    m_tokens.push_back(token);
}


void token::Tokens::clear() {
    m_tokens.clear();
}


void token::Tokens::print() const {
    for (const token::Token& token : m_tokens) {
        std::cerr << token.format(m_source) << std::endl;
    }
}


std::size_t token::Tokens::size() const {
    return m_tokens.size();
}


std::size_t token::Tokens::getEofOcurrences() const {
    return std::count_if(
        m_tokens.begin(), m_tokens.end(), [](const token::Token& token) {
            return token.kind == token::Kind::EndOfFile;
        }
    );
}


const token::Token& token::Tokens::operator[](std::size_t index) const {
    return m_tokens[index];
}


const token::Token& token::Tokens::getLast() const {
    return m_tokens.back();
}
