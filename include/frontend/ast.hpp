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

    struct Type {
        Token base;
        std::vector<Type> subtypes{};
        ExpressionPtr value = nullptr;
    };


    // Statements


    struct VariableDecl {
        Token name;
        Type type;
        ExpressionPtr init;  // nullptr represents a declaration with no initialization
    };


    struct ReferenceDecl {
        Token name;
        ExpressionPtr reference;
    };


    struct FuncArg {
        Type type;
        Token name;
        ExpressionPtr default_value;
    };


    struct FunctionDecl {
        Type return_type;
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


    struct IndexExpr {
        ExpressionPtr object;
        ExpressionPtr index;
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


    struct RangeExpr {
        ExpressionPtr start;
        ExpressionPtr end;
        ExpressionPtr step = nullptr;
    };


    struct ListExpr {
        std::vector<ExpressionPtr> values;
    };


    struct ListComprehensionExpr {
        ExpressionPtr expression;
        Token variable;
        ExpressionPtr iterable;
        ExpressionPtr condition = nullptr;
    };


    struct DictEntry {
        ExpressionPtr key;
        ExpressionPtr value;
    };


    struct DictExpr {
        std::vector<DictEntry> entries;
    };


    // TODO: Add dict comprehensions


    using ExpressionValue = std::variant<
        IntegerLiteral,
        FloatLiteral,
        StringLiteral,
        BoolLiteral,
        IdentifierExpr,
        UnaryExpr,
        BinaryExpr,
        AssignmentExpr,
        CallExpr,
        IndexExpr,
        MemberExpr,
        UpdateExpr,
        RangeExpr,
        ListExpr,
        ListComprehensionExpr,
        DictExpr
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
    if (node.value) visit_expression(*node.value, visitor);
}

template <typename Visitor>
void visit_children(AST::FuncArg& node, Visitor& visitor) {
    if (node.default_value) visit_expression(*node.default_value, visitor);
}

template <typename Visitor>
void visit_children(AST::Type& node, Visitor& visitor) {
    if (node.value) visit_expression(*node.value, visitor);
    
    if (!node.subtypes.empty()) {
        for (AST::Type& type : node.subtypes) visitor.visit(type);
    }
}

template <typename Visitor>
void visit_children(AST::VariableDecl& node, Visitor& visitor) {
    visit_children(node.type, visitor);
    if (node.init) visit_expression(*node.init, visitor);
}

template <typename Visitor>
void visit_children(AST::ReferenceDecl& node, Visitor& visitor) {
    if (node.reference) visit_expression(*node.reference, visitor);
}

template <typename Visitor>
void visit_children(AST::FunctionDecl& node, Visitor& visitor) {
    visit_children(node.return_type, visitor);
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
void visit_children(AST::IndexExpr& node, Visitor& visitor) {
    if (node.object) visit_expression(*node.object, visitor);
    if (node.index) visit_expression(*node.index, visitor);
}

template <typename Visitor>
void visit_children(AST::MemberExpr& node, Visitor& visitor) {
    if (node.parent) visit_expression(*node.parent, visitor);
}

template <typename Visitor>
void visit_children(AST::UpdateExpr& node, Visitor& visitor) {
    if (node.target) visit_expression(*node.target, visitor);
}

template <typename Visitor>
void visit_children(AST::RangeExpr& node, Visitor& visitor) {
    if (node.start) visit_expression(*node.start, visitor);
    if (node.end) visit_expression(*node.end, visitor);
    if (node.step) visit_expression(*node.step, visitor);
}

template <typename Visitor>
void visit_children(AST::ListExpr& node, Visitor& visitor) {
    for (AST::ExpressionPtr& value : node.values) {
        visitor.visit(*value);
    }
}

template <typename Visitor>
void visit_children(AST::ListComprehensionExpr& node, Visitor& visitor) {
    if (node.expression) visit_expression(*node.expression, visitor);
    if (node.iterable) visit_expression(*node.iterable, visitor);
    if (node.condition) visit_expression(*node.condition, visitor);
}

template <typename Visitor>
void visit_children(AST::DictEntry& node, Visitor& visitor) {
    if (node.key) visit_expression(*node.key, visitor);
    if (node.value) visit_expression(*node.value, visitor);
}

template <typename Visitor>
void visit_children(AST::DictExpr& node, Visitor& visitor) {
    for (AST::DictEntry& entry: node.entries) {
        visitor.visit(entry);
    }
}


class ASTPrinter {
public:
    void print(AST::Root& root);
    const std::string& get_output() const;

    void visit(AST::Annotation& node);
    void visit(AST::CallArg& node);
    void visit(AST::FuncArg& node);
    void visit(AST::DictEntry& node);
    void visit(AST::Type& node);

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
    void visit(AST::IndexExpr& node);
    void visit(AST::MemberExpr& node);
    void visit(AST::UpdateExpr& node);
    void visit(AST::RangeExpr& node);
    void visit(AST::ListExpr& node);
    void visit(AST::ListComprehensionExpr& node);
    void visit(AST::DictExpr& node);
    void visit(AST::IntegerLiteral& node);
    void visit(AST::FloatLiteral& node);
    void visit(AST::StringLiteral& node);
    void visit(AST::BoolLiteral& node);

private:
    std::string output;
    std::size_t depth = 0;
    void write_line(const std::string& value);
};