#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;


// TODO: Implement CompileError & CompilationResult with more details
// once the pipeline is more complete
namespace constrictor {

struct CompileError {
    std::string message;
};

struct CompilationResult {
    int exitCode;
    std::string outputLevelString;
    std::vector<CompileError> errors;
};

CompilationResult compile(std::string source, std::string levelString);
CompilationResult compile(fs::path sourcePath, std::string levelString);

}  // namespace constrictor
