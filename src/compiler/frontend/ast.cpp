#include <memory>
#include <iostream>
#include <utility>

#include "compiler/frontend/tokens.hpp"
#include "compiler/frontend/ast.hpp"


ast::ExpressionPtr ast::addExpression(
    ast::ExpressionValue value, ast::Span span
) {
    return std::make_unique<ast::Expression>(
        ast::Expression{std::move(value), span}
    );
}


ast::StatementPtr ast::addStatement(
    ast::StatementValue value,
    std::vector<ast::Annotation> annotations,
    ast::StatementContext context,
    ast::Span span
) {
    return std::make_unique<ast::Statement>(
        ast::Statement{
            std::move(annotations),
            std::move(value),
            context,
            span
        }
    );
}


void AstPrinter::writeLine(const std::string& value) {
    m_output += std::string(m_treeDepth * 2, ' ') + value + "\n";
}


void AstPrinter::print(ast::Root& root) {
    m_output.clear();
    m_treeDepth = 0;

    writeLine("Root(");

    m_treeDepth++;
    visitBlock(root.statements, *this);
    m_treeDepth--;

    m_output += ")";

    std::cout << m_output << std::endl;
}


const std::string& AstPrinter::getOutput() const {
    return m_output;
}


void AstPrinter::visit(ast::Annotation& node) {
    writeLine("Annotation(");

    m_treeDepth++;
    writeLine("Name: " + node.annotation.rawText);
    writeLine("Arguments:");

    m_treeDepth++;
    visitChildren(node, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::CallArg& node) {
    writeLine("CallArg(");

    m_treeDepth++;
    if (node.name) {
        writeLine("Name: " + node.name->rawText);
    }

    if (node.value) {
        writeLine("Value:");
        m_treeDepth++;
        visitExpression(*node.value, *this);
        m_treeDepth--;
    }
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::FuncArg& node) {
    writeLine("FuncArg(");

    m_treeDepth++;
    writeLine("Name: " + node.name.rawText);

    writeLine("Type:");
    m_treeDepth++;
    visit(node.type);
    m_treeDepth--;

    if (node.defaultValue) {
        writeLine("Default:");
        m_treeDepth++;
        visitExpression(*node.defaultValue, *this);
        m_treeDepth--;
    }

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::DictEntry& node) {
    writeLine("DictEntry(");

    m_treeDepth++;
    
    writeLine("Key:");

    m_treeDepth++;
    if (node.key) visitExpression(*node.key, *this);
    m_treeDepth--;

    writeLine("Value:");

    m_treeDepth++;
    if (node.value) visitExpression(*node.value, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::Type& node) {
    writeLine("BaseType: " + node.base.rawText);

    if (node.value) {
        writeLine("Value:");
        m_treeDepth++;
        visitExpression(*node.value, *this);
        m_treeDepth--;  
    } 
    
    if (!node.subtypes.empty()) {
        writeLine("Subtypes:");
        m_treeDepth++;
        for (ast::Type& type : node.subtypes) visit(type);
        m_treeDepth--;
    }
}


void AstPrinter::visit(ast::VariableDecl& node) {
    writeLine("VariableDecl(");

    m_treeDepth++;
    writeLine("Name: " + node.name.rawText);

    writeLine("Type:");
    m_treeDepth++;
    visit(node.type);
    m_treeDepth--;

    if (node.init) {
        writeLine("Initial value:");

        m_treeDepth++;
        visitExpression(*node.init, *this);
        m_treeDepth--;
    }
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ReferenceDecl& node) {
    writeLine("ReferenceDecl(");

    m_treeDepth++;
    writeLine("Name: " + node.name.rawText);

    if (node.reference) {
        writeLine("Reference:");

        m_treeDepth++;
        visitExpression(*node.reference, *this);
        m_treeDepth--;
    }
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::FunctionDecl& node) {
    writeLine("FunctionDecl(");
    
    m_treeDepth++;
    writeLine("Name: " + node.name.rawText);

    writeLine("ReturnType:");
    m_treeDepth++;
    visit(node.returnType);
    m_treeDepth--;


    if (!node.args.empty()) {
        writeLine("Arguments:");

        m_treeDepth++;
        for (ast::FuncArg& argument : node.args) visit(argument);
        m_treeDepth--;
    }

    writeLine("Body:");

    m_treeDepth++;
    visitBlock(node.body, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::IfStmt& node) {
    writeLine("IfStmt(");
    m_treeDepth++;

    writeLine("Condition:");
    m_treeDepth++;
    if (node.condition) {
        visitExpression(*node.condition, *this);
    }
    m_treeDepth--;

    writeLine("IfBody:");

    m_treeDepth++;
    visitBlock(node.ifBody, *this);
    m_treeDepth--;

    if (!node.elseBody.empty()) {
        writeLine("ElseBody:");
        m_treeDepth++;
        visitBlock(node.elseBody, *this);
        m_treeDepth--;
    }

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ForStmt& node) {
    writeLine("ForStmt(");

    m_treeDepth++;
    writeLine("Variable: " + node.variable.rawText);
    writeLine("Iterable:");
    
    m_treeDepth++;
    if (node.iterable) {
        visitExpression(*node.iterable, *this);
    }
    m_treeDepth--;

    writeLine("Body:");

    m_treeDepth++;
    visitBlock(node.body, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::WhileStmt& node) {
    writeLine("WhileStmt(");

    m_treeDepth++;
    writeLine("Condition:");

    m_treeDepth++;
    if (node.condition) {
        visitExpression(*node.condition, *this);
    }
    m_treeDepth--;

    writeLine("Body:");

    m_treeDepth++;
    visitBlock(node.body, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::OnStmt& node) {
    writeLine("OnStmt(");

    m_treeDepth++;
    writeLine("Event:");

    m_treeDepth++;
    if (node.event) visitExpression(*node.event, *this);
    m_treeDepth--;

    writeLine("Body:");

    m_treeDepth++;
    visitBlock(node.body, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ReturnStmt& node) {
    writeLine("ReturnStmt(");

    m_treeDepth++;
    if (node.value) {
        visitExpression(*node.value, *this);
    } else {
        writeLine("Void");
    }
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ExpressionStmt& node) {
    writeLine("ExpressionStmt(");
    
    m_treeDepth++;
    visitChildren(node, *this);
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::UnaryExpr& node) {
    writeLine("UnaryExpr(");

    m_treeDepth++;
    writeLine("Operator: " + node.operatorToken.rawText);
    writeLine("Operand:");

    m_treeDepth++;
    if (node.expression) visitExpression(*node.expression, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::BinaryExpr& node) {
    writeLine("BinaryExpr(");
    m_treeDepth++;

    writeLine("Operator: " + node.operatorToken.rawText);
    writeLine("Left:");

    m_treeDepth++;
    if (node.left) visitExpression(*node.left, *this);
    m_treeDepth--;

    writeLine("Right:");

    m_treeDepth++;
    if (node.right) visitExpression(*node.right, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::AssignmentExpr& node) {
    writeLine("AssignmentExpr(");

    m_treeDepth++;
    
    writeLine("Operator: " + node.operatorToken.rawText);
    writeLine("Target:");

    m_treeDepth++;
    if (node.target) {
        visitExpression(*node.target, *this);
    }
    m_treeDepth--;

    writeLine("Value:");

    m_treeDepth++;
    if (node.value) {
        visitExpression(*node.value, *this);
    }
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::CallExpr& node) {
    writeLine("CallExpr(");
    m_treeDepth++;

    writeLine("Callee:");

    m_treeDepth++;
    if (node.callee) visitExpression(*node.callee, *this);
    m_treeDepth--;

    if (!node.args.empty()) {
        writeLine("Arguments:");
    
        m_treeDepth++;
        for (ast::CallArg& argument : node.args) visit(argument);
        m_treeDepth--;
    }
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::IndexExpr& node) {
    writeLine("IndexExpr(");
    m_treeDepth++;

    writeLine("Object:");

    m_treeDepth++;
    if (node.object) visitExpression(*node.object, *this);
    m_treeDepth--;

    writeLine("Index:");

    m_treeDepth++;
    if (node.index) visitExpression(*node.index, *this);
    m_treeDepth--;
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::MemberExpr& node) {
    writeLine("MemberExpr(");

    m_treeDepth++;

    writeLine("Member: " + node.member.rawText);
    writeLine("Parent:");
    m_treeDepth++;
    if (node.parent)  visitExpression(*node.parent, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::UpdateExpr& node) {
    const std::string order =
        node.order == ast::UpdateOrder::Postfix ? "Postfix" : "Prefix";

    writeLine("UpdateExpr(");

    m_treeDepth++;

    writeLine("Operator: " + node.operatorToken.rawText);
    writeLine("Order: " + order);
    writeLine("Target:");

    m_treeDepth++;
    if (node.target) visitExpression(*node.target, *this);
    m_treeDepth--;

    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::RangeExpr& node) {
    writeLine("RangeExpr(");
    m_treeDepth++;

    writeLine("Start:");

    m_treeDepth++;
    if (node.start) visitExpression(*node.start, *this);
    m_treeDepth--;

    writeLine("End:");

    m_treeDepth++;
    if (node.end) visitExpression(*node.end, *this);
    m_treeDepth--;

    if (node.step) {
        writeLine("Step:");
        m_treeDepth++;
        visitExpression(*node.step, *this);
        m_treeDepth--;
    }
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ListExpr& node) {
    writeLine("ListExpr(");
    m_treeDepth++;

    if (!node.values.empty()) {
        writeLine("Values:");
    
        m_treeDepth++;
        for (ast::ExpressionPtr& value : node.values) {
            visitExpression(*value, *this);
        }
        m_treeDepth--;
    }
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::ListComprehensionExpr& node) {
    writeLine("ListComprehensionExpr(");
    m_treeDepth++;

    writeLine("Variable: " + node.variable.rawText);

    writeLine("Expression:");
    m_treeDepth++;
    visitExpression(*node.expression, *this);
    m_treeDepth--;

    writeLine("Iterable:");
    m_treeDepth++;
    visitExpression(*node.iterable, *this);
    m_treeDepth--;

    if (node.condition) {
        writeLine("Condition:");
    
        m_treeDepth++;
        visitExpression(*node.condition, *this);
        m_treeDepth--;
    }
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::DictExpr& node) {
    writeLine("DictExpr(");
    m_treeDepth++;

    if (!node.entries.empty()) {
        writeLine("Entries:");
    
        m_treeDepth++;
        for (ast::DictEntry& entry : node.entries) visit(entry);
        m_treeDepth--;
    }
    
    m_treeDepth--;

    writeLine(")");
}


void AstPrinter::visit(ast::IdentifierExpr& node) {
    writeLine("IdentifierExpr: " + node.name.rawText);
}


void AstPrinter::visit(ast::IntegerLiteral& node) {
    writeLine("IntegerLiteral: " + std::to_string(node.value));
}


void AstPrinter::visit(ast::FloatLiteral& node) {
    writeLine("FloatLiteral: " + std::to_string(node.value));
}


void AstPrinter::visit(ast::StringLiteral& node) {
    writeLine("StringLiteral: " + node.value);
}


void AstPrinter::visit(ast::BoolLiteral& node) {
    std::string value = (node.value) ? "true" : "false";
    writeLine("BoolLiteral: " + value);
}
