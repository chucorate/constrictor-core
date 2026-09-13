#pragma once
#include <memory>
#include <variant>
#include <vector>
#include <optional>
#include <string>

#include "frontend/tokens.hpp"


namespace AST{
    struct Span {
        std::size_t start_token;
        std::size_t end_token;
    };

    struct Statement;
    struct Expression;

    using StatementPtr = std::unique_ptr<Statement>;
    using ExpressionPtr = std::unique_ptr<Expression>;

    struct CallArg {
        std::optional<Token> name;
        ExpressionPtr value;
    };


    // Statements


    struct VariableDecl {
        Token name;
        Token type;
        ExpressionPtr init;  // nullptr represents a declaration with no initialization
    };


    struct AssignmentStmt {
        ExpressionPtr target;
        ExpressionPtr value;
    };


    struct FuncArg {
        Token type;
        Token name;
        ExpressionPtr default_value;
    };


    struct FunctionDecl {
        Token type;
        Token name;
        std::vector<FuncArg> args;
        std::vector<StatementPtr> body;
    };


    struct IfStmt {
        ExpressionPtr condition;
        std::vector<StatementPtr> if_body;
        std::vector<StatementPtr> else_body;
    };


    struct ForStmt {
        Token variable;
        ExpressionPtr iterable;
        std::vector<StatementPtr> body;
    };


    struct WhileStmt {
        ExpressionPtr condition;
        std::vector<StatementPtr> body;
    };


    struct OnStmt {
        ExpressionPtr event;
        std::vector<StatementPtr> body;
    };


    struct ReturnStmt {
        ExpressionPtr value;  // nullptr represents no returned value
    };


    struct ExpressionStmt {
        ExpressionPtr expression;
    };


    using StatementValue = std::variant<
        VariableDecl,
        FunctionDecl,
        AssignmentStmt,
        IfStmt,
        ForStmt,
        WhileStmt,
        OnStmt,
        ReturnStmt,
        ExpressionStmt
    >;

    
    struct Annotation {
        Token annotation;
        std::vector<CallArg> args;
    };


    enum class StatementContext {
        TopLevel,
        Block
    };


    struct Statement {
        std::vector<Annotation> annotations;
        StatementValue value;
        StatementContext context;
        Span span;
    };


    // Expressions


    struct IdentifierExpr {
        Token name;
    };


    struct IntegerLiteral {
        Token token;
        std::int64_t value;
    };


    struct FloatLiteral {
        Token token;
        float value;
    };


    struct StringLiteral {
        Token token;
        std::string value;
    };


    struct BoolLiteral {
        Token token;
        bool value;
    };


    struct UnaryExpr {
        ExpressionPtr expression;
        Token operator_token;
    };


    struct BinaryExpr {
        ExpressionPtr left;
        Token operator_token;
        ExpressionPtr right;
    };


    struct CallExpr {
        ExpressionPtr callee;
        std::vector<CallArg> args;
    };


    struct MemberExpr {
        ExpressionPtr parent;
        Token member;
    };
    
    
    enum class UpdateOrder {
        Prefix,
        Postfix
    };


    struct UpdateExpr {
        ExpressionPtr target;
        Token operator_token;
        UpdateOrder order;
    };


    using ExpressionValue = std::variant<
        IdentifierExpr,
        IntegerLiteral,
        FloatLiteral,
        StringLiteral,
        BoolLiteral,
        UnaryExpr,
        BinaryExpr,
        CallExpr,
        MemberExpr,
        UpdateExpr
    >;

    struct Expression {
        ExpressionValue value;
        Span span;
    };


    // Root


    struct Root {
        std::vector<StatementPtr> statements;
    };
}
