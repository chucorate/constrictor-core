#pragma once
#include <memory>
#include <string>

#include "compiler/frontend/ast.hpp"
#include "compiler/frontend/tokens.hpp"


enum class DataType {
    Variable,
    Function,
    Parameter,
};


struct DataRow {
    std::string identifier;
    DataType type;
    TokenKind kind;
    SourcePosition declarationPos;
    std::vector<SourcePosition> usagePos;
    const ast::StatementPtr* location;
    std::size_t scopeLevel;
};


class Scope {
public:
    std::shared_ptr<Scope> m_parent;
    std::unordered_map<std::string, DataRow> m_lut;

    Scope(std::shared_ptr<Scope> parent = nullptr) : m_parent(parent) {}
};


class LookupTable {
public:
    LookupTable();

    void enterScope();
    void exitScope();

    bool insertDeclaration(
        const Token& identifier,
        const DataType& type,
        const Token& kindToken,
        const ast::StatementPtr* location
    );


private:
    std::shared_ptr<Scope> m_currentScope;
    std::size_t m_scopeLevel;
};
