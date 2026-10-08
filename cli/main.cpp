#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "constrictor/compiler.hpp"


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

    // TODO: Add level string parser
    std::string levelString;

    auto compilationResult = constrictor::compile(source, levelString);
    
    return compilationResult.exitCode;
}
