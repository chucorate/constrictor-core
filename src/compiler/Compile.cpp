#include "Constrictor/Compile.hpp"

#include <filesystem>

#include "Compiler.hpp"


namespace fs = std::filesystem;


constrictor::CompilationResult constrictor::compile(
    fs::path sourcePath, std::string levelString
) {
    constrictor::Compiler compiler{sourcePath, levelString};
    return compiler.compile();
}


constrictor::CompilationResult constrictor::compile(
    std::string source, std::string levelString
) {
    constrictor::Compiler compiler{source, levelString};
    return compiler.compile();
}
