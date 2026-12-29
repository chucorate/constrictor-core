#pragma once

#include "compiler/source.hpp"
#include "constrictor/compile.hpp"

namespace constrictor {

class Compiler {
public:
    Compiler(fs::path sourcePath, std::string levelString);
    Compiler(std::string source, std::string levelString);

    CompilationResult compile();

private:
    const SourceCode m_source;

    inline bool parse();
    inline bool optimize();
    inline bool codegen();
};

}  // namespace constrictor
