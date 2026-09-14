#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "lookup_table.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "frontend/semantic_analyzer.hpp"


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
        lexer.print_errors();
        return 1;
    }

    lexer.print();

    const std::vector<Token>& tokens = lexer.get_tokens();

    // Parsing step
    Parser parser(tokens);

    if (!parser.parse()) return 1;

    AST::Root& ast_root = parser.get_root();

    ASTPrinter ast_printer;

    ast_printer.print(ast_root);

    // Semantic Analysis
    SemanticAnalyzer semantic_analyzer(ast_root);

    if (!semantic_analyzer.analyze()) return 1;

    LookupTable lookup_table = semantic_analyzer.get_lut();

    return 0;
}
