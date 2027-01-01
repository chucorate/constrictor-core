#pragma once

#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "../utils/Format.hpp"
#include "Source.hpp"


namespace error {


enum class ErrorKind { LexerError, ParseError, SemanticError };
enum class LabelKind { Error, Warn, Help };
const std::string getLabelColor(LabelKind labelKind);


struct KindInfo {
    std::string kind;
    std::string color;
};


struct Info {
    source::Span span;
    std::optional<std::string> message;
    LabelKind labelKind;
};


struct CompileError {
    ErrorKind kind;
    std::string message;
    source::Span span;
    std::optional<std::string> helpMessage;
    std::vector<Info> info;
};


class Handler {
public:
    Handler(const SourceCode& source);

    bool hasErrors() const;
    void clear();
    void print() const;
    void append(CompileError error);

    const std::vector<CompileError>& getErrors() const;


private:
    const SourceCode& m_source;
    std::vector<CompileError> m_errors;

    std::string formatError(const CompileError& error) const;
    std::string formatErrorMessage(const CompileError& error) const;
    std::string formatHelpMessage(const CompileError& error) const;
    static std::string addErrorIndicator(
        const std::size_t offset, const std::size_t size
    );
    static std::string addNewline(const std::string prefix, const std::string& line);
};


};  // namespace error
