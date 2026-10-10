#pragma once

#include "compiler/frontend/ast.hpp"
#include "compiler/lookup_table.hpp"


class SemanticAnalyzer {
public:
    SemanticAnalyzer(const ast::Root& astRoot);
    bool analyze();
    const LookupTable& getLut() const;

private:
    LookupTable m_lookupTable;
};