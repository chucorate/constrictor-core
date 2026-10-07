#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "compiler/lookup_table.hpp"
#include "compiler/frontend/lexer.hpp"
#include "compiler/frontend/parser.hpp"
#include "compiler/frontend/semantic_analyzer.hpp"


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Only one .cogd can be entered file can be entered." << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);

    if (!file.is_open()) {
        std::cerr << "File is not open." << std::endl;
        return 1;
    }

    std::string source{
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    };

    // Lexing step
    Lexer lexer(source);

    if (!lexer.tokenize()) {
        lexer.printErrors();
        return 1;
    }

    lexer.print();

    const std::vector<Token>& tokens = lexer.getTokens();

    // Parsing step
    Parser parser(tokens);

    if (!parser.parse()) return 1;

    ast::Root& astRoot = parser.getRoot();

    AstPrinter astPrinter;

    astPrinter.print(astRoot);

    // Semantic Analysis
    SemanticAnalyzer semanticAnalyzer(astRoot);

    if (!semanticAnalyzer.analyze()) return 1;

    LookupTable lookupTable = semanticAnalyzer.getLut();

    return 0;
}
