#include "compiler.hpp"

#include <filesystem>
#include <string>

#include "./frontend/lexer.hpp"
#include "./frontend/parser.hpp"
#include "./frontend/semantic_analyzer.hpp"
#include "lookup_table.hpp"


namespace fs = std::filesystem;


// TODO: Complete
constrictor::Compiler::Compiler(std::string source, std::string levelString)
    : m_source{source, "FROMSOURCESTRING"} {}


constrictor::Compiler::Compiler(fs::path sourcePath, std::string levelString)
    : m_source(SourceCode::fromPath(sourcePath)) {}


bool constrictor::Compiler::parse() {
    // Lexing step
    Lexer lexer{m_source};

    if (!lexer.tokenize()) {
        lexer.errors().print();
        return false;
    }

    const token::Tokens& tokens = lexer.tokens();
    tokens.print();

    // Parsing step
    Parser parser{tokens, m_source};

    if (!parser.parse()) {
        parser.errors().print();
        return false;
    }

    ast::Root& astRoot = parser.getRoot();

    AstPrinter astPrinter;

    astPrinter.print(astRoot);

    // Semantic Analysis
    SemanticAnalyzer semanticAnalyzer{astRoot};

    if (!semanticAnalyzer.analyze()) { return false; }

    LookupTable lookupTable = semanticAnalyzer.getLut();

    // ... Add more stuff

    return true;
}


bool constrictor::Compiler::optimize() {
    // BIGTODO
    return true;
}


bool constrictor::Compiler::codegen() {
    // BIGTODO
    return true;
}


constrictor::CompilationResult constrictor::Compiler::compile() {
    CompilationResult result;

    if (!parse()) {
        result.exitCode = 1;
        return result;
    }

    if (!optimize()) {
        result.exitCode = 2;
        return result;
    }

    if (!codegen()) {
        result.exitCode = 3;
        return result;
    }

    // If successful:
    result.exitCode = 0;

    return result;
}
