#pragma once
#include <string>
#include <memory>

#include "frontend/tokens.hpp"
#include "frontend/ast.hpp"


enum class DataType{
    Variable,
    Function,
    Parameter,
};


struct DataRow{
    std::string identifier;
    DataType type;
    TokenKind kind;
    SourcePosition declaration_pos;
    std::vector<SourcePosition> usage_pos;
    const AST::StatementPtr* location;
    std::size_t scope_level;
};


class Scope{
public:
    std::shared_ptr<Scope> parent;
    std::unordered_map<std::string, DataRow> lut;

    Scope(std::shared_ptr<Scope> parent = nullptr) : parent(parent) {}
};


class LookupTable{
public:
    LookupTable();

    void enter_scope();
    void exit_scope();

    bool insert_declaration(
        const Token &identifier, 
        const DataType &type,
        const Token &kind_token, 
        const AST::StatementPtr* location
    );


private:
    std::shared_ptr<Scope> current_scope;
    std::size_t scope_level;
};
