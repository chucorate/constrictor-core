#include <memory>
#include <iostream>
#include <utility>

#include "frontend/tokens.hpp"
#include "frontend/ast.hpp"


AST::ExpressionPtr AST::add_expression(
    AST::ExpressionValue value, AST::Span span
) {
    return std::make_unique<AST::Expression>(
        AST::Expression{std::move(value), span}
    );
}


AST::StatementPtr AST::add_statement(
    AST::StatementValue value,
    std::vector<AST::Annotation> annotations,
    AST::StatementContext context,
    AST::Span span
) {
    return std::make_unique<AST::Statement>(
        AST::Statement{
            std::move(annotations),
            std::move(value),
            context,
            span
        }
    );
}


void ASTPrinter::write_line(const std::string& value) {
    output += std::string(depth * 2, ' ') + value + "\n";
}


void ASTPrinter::print(AST::Root& root) {
    output.clear();
    depth = 0;

    write_line("Root(");

    depth++;
    visit_block(root.statements, *this);
    depth--;

    output += ")";

    std::cout << output << std::endl;
}


const std::string& ASTPrinter::get_output() const {
    return output;
}


void ASTPrinter::visit(AST::Annotation& node) {
    write_line("Annotation(");

    depth++;
    write_line("Name: " + node.annotation.raw_text);
    write_line("Arguments:");

    depth++;
    visit_children(node, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::CallArg& node) {
    write_line("CallArg(");

    depth++;
    if (node.name) {
        write_line("Name: " + node.name->raw_text);
    }

    if (node.value) {
        write_line("Value:");
        depth++;
        visit_expression(*node.value, *this);
        depth--;
    }
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::FuncArg& node) {
    write_line("FuncArg(");

    depth++;
    write_line("Type: " + node.type.raw_text);
    write_line("Name: " + node.name.raw_text);

    if (node.default_value) {
        write_line("Default:");
        depth++;
        visit_expression(*node.default_value, *this);
        depth--;
    }

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::VariableDecl& node) {
    write_line("VariableDecl(");

    depth++;
    write_line("Type: " + node.type.raw_text);
    write_line("Name: " + node.name.raw_text);

    if (node.init) {
        write_line("Initial value:");

        depth++;
        visit_expression(*node.init, *this);
        depth--;
    }
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::ReferenceDecl& node) {
    write_line("ReferenceDecl(");

    depth++;
    write_line("Name: " + node.name.raw_text);

    if (node.reference) {
        write_line("Reference:");

        depth++;
        visit_expression(*node.reference, *this);
        depth--;
    }
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::FunctionDecl& node) {
    write_line("FunctionDecl(");
    
    depth++;
    write_line("ReturnType: " + node.return_type.raw_text);
    write_line("Name: " + node.name.raw_text);

    if (!node.args.empty()) {
        write_line("Arguments:");

        depth++;
        for (AST::FuncArg& argument : node.args) visit(argument);
        depth--;
    }

    write_line("Body:");

    depth++;
    visit_block(node.body, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::IfStmt& node) {
    write_line("IfStmt(");
    depth++;

    write_line("Condition:");
    depth++;
    if (node.condition) {
        visit_expression(*node.condition, *this);
    }
    depth--;

    write_line("IfBody:");

    depth++;
    visit_block(node.if_body, *this);
    depth--;

    if (!node.else_body.empty()) {
        write_line("ElseBody:");
        depth++;
        visit_block(node.else_body, *this);
        depth--;
    }

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::ForStmt& node) {
    write_line("ForStmt(");

    depth++;
    write_line("Variable: " + node.variable.raw_text);
    write_line("Iterable:");
    
    depth++;
    if (node.iterable) {
        visit_expression(*node.iterable, *this);
    }
    depth--;

    write_line("Body:");

    depth++;
    visit_block(node.body, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::WhileStmt& node) {
    write_line("WhileStmt(");

    depth++;
    write_line("Condition:");

    depth++;
    if (node.condition) {
        visit_expression(*node.condition, *this);
    }
    depth--;

    write_line("Body:");

    depth++;
    visit_block(node.body, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::OnStmt& node) {
    write_line("OnStmt(");

    depth++;
    write_line("Event:");

    depth++;
    if (node.event) visit_expression(*node.event, *this);
    depth--;

    write_line("Body:");

    depth++;
    visit_block(node.body, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::ReturnStmt& node) {
    write_line("ReturnStmt(");

    depth++;
    if (node.value) {
        visit_expression(*node.value, *this);
    } else {
        write_line("Void");
    }
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::ExpressionStmt& node) {
    write_line("ExpressionStmt(");
    
    depth++;
    visit_children(node, *this);
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::UnaryExpr& node) {
    write_line("UnaryExpr(");

    depth++;
    write_line("Operator: " + node.operator_token.raw_text);
    write_line("Operand:");

    depth++;
    if (node.expression) visit_expression(*node.expression, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::BinaryExpr& node) {
    write_line("BinaryExpr(");
    depth++;

    write_line("Operator: " + node.operator_token.raw_text);
    write_line("Left:");

    depth++;
    if (node.left) visit_expression(*node.left, *this);
    depth--;

    write_line("Right:");

    depth++;
    if (node.right) visit_expression(*node.right, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::AssignmentExpr& node) {
    write_line("AssignmentExpr(");

    depth++;
    
    write_line("Operator: " + node.operator_token.raw_text);
    write_line("Target:");

    depth++;
    if (node.target) {
        visit_expression(*node.target, *this);
    }
    depth--;

    write_line("Value:");

    depth++;
    if (node.value) {
        visit_expression(*node.value, *this);
    }
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::CallExpr& node) {
    write_line("CallExpr(");
    depth++;

    write_line("Callee:");

    depth++;
    if (node.callee) visit_expression(*node.callee, *this);
    depth--;

    if (!node.args.empty()) {
        write_line("Arguments:");
    
        depth++;
        for (AST::CallArg& argument : node.args) visit(argument);
        depth--;
    }
    
    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::MemberExpr& node) {
    write_line("MemberExpr(");

    depth++;

    write_line("Member: " + node.member.raw_text);
    write_line("Parent:");
    depth++;
    if (node.parent)  visit_expression(*node.parent, *this);
    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::UpdateExpr& node) {
    const std::string order =
        node.order == AST::UpdateOrder::Postfix ? "Postfix" : "Prefix";

    write_line("UpdateExpr(");

    depth++;

    write_line("Operator: " + node.operator_token.raw_text);
    write_line("Order: " + order);
    write_line("Target:");

    depth++;
    if (node.target) visit_expression(*node.target, *this);

    depth--;

    depth--;

    write_line(")");
}


void ASTPrinter::visit(AST::IdentifierExpr& node) {
    write_line("IdentifierExpr: " + node.name.raw_text);
}


void ASTPrinter::visit(AST::IntegerLiteral& node) {
    write_line("IntegerLiteral: " + std::to_string(node.value));
}


void ASTPrinter::visit(AST::FloatLiteral& node) {
    write_line("FloatLiteral: " + std::to_string(node.value));
}


void ASTPrinter::visit(AST::StringLiteral& node) {
    write_line("StringLiteral: " + node.value);
}


void ASTPrinter::visit(AST::BoolLiteral& node) {
    std::string value = (node.value) ? "true" : "false";
    write_line("BoolLiteral: " + value);
}
