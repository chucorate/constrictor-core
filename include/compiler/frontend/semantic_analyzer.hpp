#pragma once

#include "compiler/lookup_table.hpp"
#include "compiler/frontend/ast.hpp"


class SemanticAnalyzer {
public:
    SemanticAnalyzer(const ast::Root& astRoot);
    bool analyze();
    const LookupTable& getLut() const;
    
private:
    LookupTable m_lookupTable;
};