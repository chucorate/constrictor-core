#pragma once

#include "lookup_table.hpp"
#include "frontend/ast.hpp"


class SemanticAnalyzer {
public:
    SemanticAnalyzer(const AST::Root& ast_root);
    bool analyze();
    const LookupTable& get_lut() const;
    
private:
    LookupTable lookup_table;
};