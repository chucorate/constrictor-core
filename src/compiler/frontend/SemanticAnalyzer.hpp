#pragma once

#include "../LookupTable.hpp"
#include "Ast.hpp"


class SemanticAnalyzer {
public:
    SemanticAnalyzer(const ast::Root& astRoot);
    bool analyze();
    const LookupTable& getLut() const;

private:
    LookupTable m_lookupTable;
};