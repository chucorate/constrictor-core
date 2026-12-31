#include <filesystem>
#include <iostream>
#include <string>

#include "constrictor/compile.hpp"

namespace fs = std::filesystem;


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Only one .cogd file can be entered." << std::endl;
        return 1;
    }

    fs::path sourcePath{argv[1]};

    // TODO: Add level string parser
    std::string levelString;

    auto compilationResult = constrictor::compile(sourcePath, levelString);

    return compilationResult.exitCode;
}
