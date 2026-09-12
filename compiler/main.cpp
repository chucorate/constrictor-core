#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "lexer.hpp"


std::vector<Token> get_tokens(std::string source) {
    Lexer lexer(source);

    if (lexer.tokenize() == -1) {
        std::cerr << "Lexing step failed." << std::endl;
    }

    lexer.print();

    return lexer.get_tokens();
}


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

    std::vector<Token> tokens = get_tokens(source);

    return 0;
}
