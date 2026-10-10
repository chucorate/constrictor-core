#include "compiler/frontend/semantic_analyzer.hpp"


SemanticAnalyzer::SemanticAnalyzer(const ast::Root&) {}


bool SemanticAnalyzer::analyze() {
    return true;
}


const LookupTable& SemanticAnalyzer::getLut() const {
    return m_lookupTable;
}
