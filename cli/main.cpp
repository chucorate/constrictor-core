#include <string_view>
#include <iostream>
#include <string>
#include <fstream>

#include "constrictor/compiler.hpp"
#include "utils/io.hpp"


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Only one .cogd file can be entered." << std::endl;
        return 1;
    }

    std::string source = io::getTextFile(argv[1]);

    // TODO: Add level string parser
    std::string levelString;

    auto compilationResult = constrictor::compile(source, levelString);
    
    return compilationResult.exitCode;
}
