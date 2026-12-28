#include "constrictor/compiler.hpp"

#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#include "compiler/frontend/lexer.hpp"
#include "compiler/frontend/parser.hpp"
#include "compiler/frontend/semantic_analyzer.hpp"
#include "compiler/lookup_table.hpp"

constrictor::CompilationResult constrictor::compile(
    std::string sourceCode, std::string levelString
) {
    constrictor::CompilationResult result;

    const SourceCode source{sourceCode};

    // Lexing step
    Lexer lexer{source};

    if (!lexer.tokenize()) {
        lexer.errors().print();
        result.exitCode = 1;
        return result;
    }

    const token::Tokens& tokens = lexer.tokens();
    tokens.print();

    // Parsing step
    Parser parser{tokens, source};

    if (!parser.parse()) {
        parser.errors().print();
        result.exitCode = 1;
        return result;
    }

    ast::Root& astRoot = parser.getRoot();

    AstPrinter astPrinter;

    astPrinter.print(astRoot);

    // Semantic Analysis
    SemanticAnalyzer semanticAnalyzer{astRoot};

    if (!semanticAnalyzer.analyze()) {
        result.exitCode = 1;
        return result;
    }

    LookupTable lookupTable = semanticAnalyzer.getLut();

    // ... Add more stuff

    // If successful:
    result.exitCode = 0;

    return result;
}
