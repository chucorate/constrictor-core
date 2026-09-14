#include <string>
#include <memory>

#include "frontend/tokens.hpp"
#include "frontend/ast.hpp"
#include "lookup_table.hpp"


LookupTable::LookupTable() : 
    current_scope(std::make_shared<Scope>()), scope_level(0) {}


void LookupTable::enter_scope() {
    current_scope = std::make_shared<Scope>(current_scope);
    scope_level++;
}


void LookupTable::exit_scope() {
    if (current_scope->parent) {
        current_scope = current_scope->parent;
        scope_level--;
    }
}


bool LookupTable::insert_declaration(
    const Token &identifier, 
    const DataType &type,
    const Token &kind_token,
    const AST::StatementPtr* location
) {
    if (current_scope->lut.contains(identifier.raw_text)) return false;

    current_scope->lut.emplace(identifier.raw_text, DataRow{
        .identifier = identifier.raw_text, 
        .type = type,
        .kind = kind_token.kind, 
        .declaration_pos = identifier.src_pos,
        .location = location,
        .scope_level = scope_level
    });

    return true;
}
