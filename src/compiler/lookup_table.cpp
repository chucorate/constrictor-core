#include "compiler/lookup_table.hpp"

#include <memory>
#include <string>

#include "compiler/frontend/ast.hpp"
#include "compiler/frontend/tokens.hpp"


LookupTable::LookupTable()
    : m_currentScope(std::make_shared<Scope>()), m_scopeLevel(0) {}


void LookupTable::enterScope() {
    m_currentScope = std::make_shared<Scope>(m_currentScope);
    m_scopeLevel++;
}


void LookupTable::exitScope() {
    if (m_currentScope->m_parent) {
        m_currentScope = m_currentScope->m_parent;
        m_scopeLevel--;
    }
}


bool LookupTable::insertDeclaration(
    const token::Token& identifier,
    const DataType& type,
    const token::Token& kindToken,
    const ast::StatementPtr* location
) {
    if (m_currentScope->m_lut.contains(identifier.rawText)) { return false; }

    m_currentScope->m_lut.emplace(
        identifier.rawText,
        DataRow{
            .identifier = identifier.rawText,
            .type = type,
            .kind = kindToken.kind,
            .declarationPos = identifier.srcPos,
            .location = location,
            .scopeLevel = m_scopeLevel
        }
    );

    return true;
}
