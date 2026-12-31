#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;


// TODO: Implement CompilationResult with more details
// once the pipeline is more complete
namespace constrictor {

struct CompilationResult {
    int exitCode;
    std::string outputLevelString;
};

CompilationResult compile(std::string source, std::string levelString);
CompilationResult compile(fs::path sourcePath, std::string levelString);

}  // namespace constrictor
