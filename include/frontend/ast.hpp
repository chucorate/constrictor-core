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


    struct ReferenceDecl {
        Token name;
        ExpressionPtr reference;
    };


    struct FuncArg {
        Token type;
        Token name;
        ExpressionPtr default_value;
    };


    struct FunctionDecl {
        Token return_type;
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
        ReferenceDecl,
        FunctionDecl,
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
    
    
    struct AssignmentExpr {
        ExpressionPtr target;
        Token operator_token;
        ExpressionPtr value;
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
        AssignmentExpr,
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

    ExpressionPtr add_expression(ExpressionValue value, Span span = Span{0, 1});

    StatementPtr add_statement(
        StatementValue value,
        std::vector<Annotation> annotations = {},
        StatementContext context = StatementContext::TopLevel,
        Span span = Span{0, 1}
    );
}


// AST traversal templates


template <typename Visitor>
void visit_block(std::vector<AST::StatementPtr> &block, Visitor& visitor) {
    for (auto& statement_ptr : block) {
        if (statement_ptr) visit_statement(*statement_ptr, visitor);
    }
}

template <typename Visitor>
void visit_statement(AST::Statement& statement, Visitor& visitor) {
    for (AST::Annotation& annotation : statement.annotations) {
        visitor.visit(annotation);
    }
    std::visit(
        [&visitor](auto& value) {visitor.visit(value);},
        statement.value
    );
}

template <typename Visitor>
void visit_expression(AST::Expression& expression, Visitor& visitor) {
    std::visit(
        [&visitor](auto& value) {visitor.visit(value);},
        expression.value
    );
}

// Functions for searching for children depending on the AST node type

template <typename Visitor>
void visit_children(AST::Annotation& node, Visitor& visitor) {
    for (AST::CallArg& arg : node.args) {
        visitor.visit(arg);
    }
}

template <typename Visitor>
void visit_children(AST::CallArg& node, Visitor& visitor) {
    if (node.value) {visit_expression(*node.value, visitor);}
}

template <typename Visitor>
void visit_children(AST::FuncArg& node, Visitor& visitor) {
    if (node.default_value) {visit_expression(*node.default_value, visitor);}
}

template <typename Visitor>
void visit_children(AST::VariableDecl& node, Visitor& visitor) {
    if (node.init) {visit_expression(*node.init, visitor);}
}

template <typename Visitor>
void visit_children(AST::ReferenceDecl& node, Visitor& visitor) {
    if (node.reference) {visit_expression(*node.reference, visitor);}
}

template <typename Visitor>
void visit_children(AST::FunctionDecl& node, Visitor& visitor) {
    for (AST::FuncArg& arg : node.args) {
        visitor.visit(arg);
    }

    visit_block(node.body, visitor);
}

template <typename Visitor>
void visit_children(AST::IfStmt& node, Visitor& visitor) {
    if (node.condition) visit_expression(*node.condition, visitor);
    visit_block(node.if_body, visitor);
    visit_block(node.else_body, visitor);
}

template <typename Visitor>
void visit_children(AST::ForStmt& node, Visitor& visitor) {
    if (node.iterable) visit_expression(*node.iterable, visitor);
    visit_block(node.body, visitor);
}

template <typename Visitor>
void visit_children(AST::WhileStmt& node, Visitor& visitor) {
    if (node.condition) visit_expression(*node.condition, visitor);
    visit_block(node.body, visitor);
}

template <typename Visitor>
void visit_children(AST::OnStmt& node, Visitor& visitor) {
    if (node.event) visit_expression(*node.event, visitor);
    visit_block(node.body, visitor);
}

template <typename Visitor>
void visit_children(AST::ReturnStmt& node, Visitor& visitor){    
    if (node.value) visit_expression(*node.value, visitor);
}

template <typename Visitor>
void visit_children(AST::ExpressionStmt& node, Visitor& visitor) {
    if (node.expression) visit_expression(*node.expression, visitor);
}

template <typename Visitor>
void visit_children(AST::UnaryExpr& node, Visitor& visitor) {
    if (node.expression) visit_expression(*node.expression, visitor);
}

template <typename Visitor>
void visit_children(AST::BinaryExpr& node, Visitor& visitor) {
    if (node.left) visit_expression(*node.left, visitor);
    if (node.right) visit_expression(*node.right, visitor);
}

template <typename Visitor>
void visit_children(AST::AssignmentExpr& node, Visitor& visitor) {
    if (node.target) visit_expression(*node.target, visitor);
    if (node.value) visit_expression(*node.value, visitor);
}

template <typename Visitor>
void visit_children(AST::CallExpr& node, Visitor& visitor) {
    if (node.callee) visit_expression(*node.callee, visitor);

    for (AST::CallArg& arg : node.args) {
        visitor.visit(arg);
    }
}

template <typename Visitor>
void visit_children(AST::MemberExpr& node, Visitor& visitor) {
    if (node.parent) visit_expression(*node.parent, visitor);
}

template <typename Visitor>
void visit_children(AST::UpdateExpr& node, Visitor& visitor) {
    if (node.target) visit_expression(*node.target, visitor);
}


class ASTPrinter {
public:
    void print(AST::Root& root);
    const std::string& get_output() const;

    void visit(AST::Annotation& node);
    void visit(AST::CallArg& node);
    void visit(AST::FuncArg& node);

    void visit(AST::VariableDecl& node);
    void visit(AST::ReferenceDecl& node);
    void visit(AST::FunctionDecl& node);
    void visit(AST::IfStmt& node);
    void visit(AST::ForStmt& node);
    void visit(AST::WhileStmt& node);
    void visit(AST::OnStmt& node);
    void visit(AST::ReturnStmt& node);
    void visit(AST::ExpressionStmt& node);
    
    void visit(AST::IdentifierExpr& node);
    void visit(AST::UnaryExpr& node);
    void visit(AST::BinaryExpr& node);
    void visit(AST::AssignmentExpr& node);
    void visit(AST::CallExpr& node);
    void visit(AST::MemberExpr& node);
    void visit(AST::UpdateExpr& node);
    void visit(AST::IntegerLiteral& node);
    void visit(AST::FloatLiteral& node);
    void visit(AST::StringLiteral& node);
    void visit(AST::BoolLiteral& node);

private:
    std::string output;
    std::size_t depth = 0;
    void write_line(const std::string& value);
};