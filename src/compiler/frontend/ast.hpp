#pragma once
#include <memory>
#include <variant>
#include <vector>
#include <optional>
#include <string>

#include "compiler/frontend/tokens.hpp"


namespace ast{
    struct Span {
        std::size_t startToken;
        std::size_t endToken;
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
        ExpressionPtr value;  // can be null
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
        ExpressionPtr defaultValue;
    };


    struct FunctionDecl {
        Type returnType;
        Token name;
        std::vector<FuncArg> args;
        std::vector<StatementPtr> body;
    };


    struct IfStmt {
        ExpressionPtr condition;
        std::vector<StatementPtr> ifBody;
        std::vector<StatementPtr> elseBody;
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
        Token operatorToken;
    };


    struct BinaryExpr {
        ExpressionPtr left;
        Token operatorToken;
        ExpressionPtr right;
    };
    
    
    struct AssignmentExpr {
        ExpressionPtr target;
        Token operatorToken;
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
        Token operatorToken;
        UpdateOrder order;
    };


    struct RangeExpr {
        ExpressionPtr start;
        ExpressionPtr end;
        ExpressionPtr step;  // can be null
    };


    struct ListExpr {
        std::vector<ExpressionPtr> values;
    };


    struct ListComprehensionExpr {
        ExpressionPtr expression;
        Token variable;
        ExpressionPtr iterable;
        ExpressionPtr condition;  // can be null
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

    ExpressionPtr addExpression(ExpressionValue value, Span span = Span{0, 1});

    StatementPtr addStatement(
        StatementValue value,
        std::vector<Annotation> annotations = {},
        StatementContext context = StatementContext::TopLevel,
        Span span = Span{0, 1}
    );
}


// AST traversal templates


template <typename Visitor>
void visitBlock(std::vector<ast::StatementPtr> &block, Visitor& visitor) {
    for (auto& statementPtr : block) {
        if (statementPtr) visitStatement(*statementPtr, visitor);
    }
}

template <typename Visitor>
void visitStatement(ast::Statement& statement, Visitor& visitor) {
    for (ast::Annotation& annotation : statement.annotations) {
        visitor.visit(annotation);
    }
    std::visit(
        [&visitor](auto& value) {visitor.visit(value);},
        statement.value
    );
}

template <typename Visitor>
void visitExpression(ast::Expression& expression, Visitor& visitor) {
    std::visit(
        [&visitor](auto& value) {visitor.visit(value);},
        expression.value
    );
}

// Functions for searching for children depending on the AST node type

template <typename Visitor>
void visitChildren(ast::Annotation& node, Visitor& visitor) {
    for (ast::CallArg& arg : node.args) {
        visitor.visit(arg);
    }
}

template <typename Visitor>
void visitChildren(ast::CallArg& node, Visitor& visitor) {
    if (node.value) visitExpression(*node.value, visitor);
}

template <typename Visitor>
void visitChildren(ast::FuncArg& node, Visitor& visitor) {
    if (node.defaultValue) visitExpression(*node.defaultValue, visitor);
}

template <typename Visitor>
void visitChildren(ast::Type& node, Visitor& visitor) {
    if (node.value) visitExpression(*node.value, visitor);
    
    if (!node.subtypes.empty()) {
        for (ast::Type& type : node.subtypes) visitor.visit(type);
    }
}

template <typename Visitor>
void visitChildren(ast::VariableDecl& node, Visitor& visitor) {
    visitChildren(node.type, visitor);
    if (node.init) visitExpression(*node.init, visitor);
}

template <typename Visitor>
void visitChildren(ast::ReferenceDecl& node, Visitor& visitor) {
    if (node.reference) visitExpression(*node.reference, visitor);
}

template <typename Visitor>
void visitChildren(ast::FunctionDecl& node, Visitor& visitor) {
    visitChildren(node.returnType, visitor);
    for (ast::FuncArg& arg : node.args) {
        visitor.visit(arg);
    }

    visitBlock(node.body, visitor);
}

template <typename Visitor>
void visitChildren(ast::IfStmt& node, Visitor& visitor) {
    if (node.condition) visitExpression(*node.condition, visitor);
    visitBlock(node.ifBody, visitor);
    visitBlock(node.elseBody, visitor);
}

template <typename Visitor>
void visitChildren(ast::ForStmt& node, Visitor& visitor) {
    if (node.iterable) visitExpression(*node.iterable, visitor);
    visitBlock(node.body, visitor);
}

template <typename Visitor>
void visitChildren(ast::WhileStmt& node, Visitor& visitor) {
    if (node.condition) visitExpression(*node.condition, visitor);
    visitBlock(node.body, visitor);
}

template <typename Visitor>
void visitChildren(ast::OnStmt& node, Visitor& visitor) {
    if (node.event) visitExpression(*node.event, visitor);
    visitBlock(node.body, visitor);
}

template <typename Visitor>
void visitChildren(ast::ReturnStmt& node, Visitor& visitor){    
    if (node.value) visitExpression(*node.value, visitor);
}

template <typename Visitor>
void visitChildren(ast::ExpressionStmt& node, Visitor& visitor) {
    if (node.expression) visitExpression(*node.expression, visitor);
}

template <typename Visitor>
void visitChildren(ast::UnaryExpr& node, Visitor& visitor) {
    if (node.expression) visitExpression(*node.expression, visitor);
}

template <typename Visitor>
void visitChildren(ast::BinaryExpr& node, Visitor& visitor) {
    if (node.left) visitExpression(*node.left, visitor);
    if (node.right) visitExpression(*node.right, visitor);
}

template <typename Visitor>
void visitChildren(ast::AssignmentExpr& node, Visitor& visitor) {
    if (node.target) visitExpression(*node.target, visitor);
    if (node.value) visitExpression(*node.value, visitor);
}

template <typename Visitor>
void visitChildren(ast::CallExpr& node, Visitor& visitor) {
    if (node.callee) visitExpression(*node.callee, visitor);

    for (ast::CallArg& arg : node.args) {
        visitor.visit(arg);
    }
}

template <typename Visitor>
void visitChildren(ast::IndexExpr& node, Visitor& visitor) {
    if (node.object) visitExpression(*node.object, visitor);
    if (node.index) visitExpression(*node.index, visitor);
}

template <typename Visitor>
void visitChildren(ast::MemberExpr& node, Visitor& visitor) {
    if (node.parent) visitExpression(*node.parent, visitor);
}

template <typename Visitor>
void visitChildren(ast::UpdateExpr& node, Visitor& visitor) {
    if (node.target) visitExpression(*node.target, visitor);
}

template <typename Visitor>
void visitChildren(ast::RangeExpr& node, Visitor& visitor) {
    if (node.start) visitExpression(*node.start, visitor);
    if (node.end) visitExpression(*node.end, visitor);
    if (node.step) visitExpression(*node.step, visitor);
}

template <typename Visitor>
void visitChildren(ast::ListExpr& node, Visitor& visitor) {
    for (ast::ExpressionPtr& value : node.values) {
        visitor.visit(*value);
    }
}

template <typename Visitor>
void visitChildren(ast::ListComprehensionExpr& node, Visitor& visitor) {
    if (node.expression) visitExpression(*node.expression, visitor);
    if (node.iterable) visitExpression(*node.iterable, visitor);
    if (node.condition) visitExpression(*node.condition, visitor);
}

template <typename Visitor>
void visitChildren(ast::DictEntry& node, Visitor& visitor) {
    if (node.key) visitExpression(*node.key, visitor);
    if (node.value) visitExpression(*node.value, visitor);
}

template <typename Visitor>
void visitChildren(ast::DictExpr& node, Visitor& visitor) {
    for (ast::DictEntry& entry: node.entries) {
        visitor.visit(entry);
    }
}


class AstPrinter {
public:
    void print(ast::Root& root);
    const std::string& getOutput() const;

    void visit(ast::Annotation& node);
    void visit(ast::CallArg& node);
    void visit(ast::FuncArg& node);
    void visit(ast::DictEntry& node);
    void visit(ast::Type& node);

    void visit(ast::VariableDecl& node);
    void visit(ast::ReferenceDecl& node);
    void visit(ast::FunctionDecl& node);
    void visit(ast::IfStmt& node);
    void visit(ast::ForStmt& node);
    void visit(ast::WhileStmt& node);
    void visit(ast::OnStmt& node);
    void visit(ast::ReturnStmt& node);
    void visit(ast::ExpressionStmt& node);
    
    void visit(ast::IdentifierExpr& node);
    void visit(ast::UnaryExpr& node);
    void visit(ast::BinaryExpr& node);
    void visit(ast::AssignmentExpr& node);
    void visit(ast::CallExpr& node);
    void visit(ast::IndexExpr& node);
    void visit(ast::MemberExpr& node);
    void visit(ast::UpdateExpr& node);
    void visit(ast::RangeExpr& node);
    void visit(ast::ListExpr& node);
    void visit(ast::ListComprehensionExpr& node);
    void visit(ast::DictExpr& node);
    void visit(ast::IntegerLiteral& node);
    void visit(ast::FloatLiteral& node);
    void visit(ast::StringLiteral& node);
    void visit(ast::BoolLiteral& node);

private:
    std::string m_output;
    std::size_t m_treeDepth = 0;
    void writeLine(const std::string& value);
};