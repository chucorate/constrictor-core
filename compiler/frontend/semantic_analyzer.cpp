#include "frontend/semantic_analyzer.hpp"


SemanticAnalyzer::SemanticAnalyzer(const AST::Root&) {}


bool SemanticAnalyzer::analyze() {
	return true;
}


const LookupTable& SemanticAnalyzer::get_lut() const {
	return lookup_table;
}
