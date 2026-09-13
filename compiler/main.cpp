#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"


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

    return 0;
}
