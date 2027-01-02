#pragma once
#include <string>
#include <vector>

#include "../Errors.hpp"
#include "../Source.hpp"
#include "Ast.hpp"
#include "Tokens.hpp"


class Parser {
public:
    Parser(const token::Tokens& tokens, const SourceCode& source);
    bool parse();
    ast::Root& getRoot();
    const ast::Root& getRoot() const;
    const error::Handler& errors() const;

private:
    const token::Tokens& m_tokens;
    std::size_t m_currentTokenPos;

    ast::Root m_root;

    error::Handler m_errors;
    error::CompileError addError(
        std::string message, token::Span span, error::Details details = {}
    );

    const token::Token& peekToken(std::size_t offset = 0) const;
    const token::Token& consumeToken(
        token::Kind kind, std::string errorMessage, error::Details details = {}
    );

    inline bool check(token::Kind kind, std::size_t offset = 0) const;
    inline void consumeEndOfStmt();
    inline void skipNewlines();

    // Recursive descent

    inline bool isEndOfStmt(std::size_t offset = 0) const;
    inline bool isFunctionStarter() const;
    inline bool isDeclarationStarter() const;
    inline bool isAssignmentOperator(token::Kind kind) const;
    inline bool isExpressionStarter() const;
    inline bool isLvalue(ast::Expression& expression) const;

    ast::StatementPtr parseStatement(
        ast::StatementContext context = ast::StatementContext::TopLevel
    );
    ast::StatementValue parseStatementValue(ast::StatementContext context);

    std::vector<ast::Annotation> parseAnnotations();
    std::vector<ast::CallArg> parseCallArgs();
    std::vector<ast::FuncArg> parseFuncArgs();
    std::vector<ast::StatementPtr> parseBlock();

    ast::Type parseType();
    ast::VariableDecl parseDeclaration();
    ast::ReferenceDecl parseReference();
    ast::FunctionDecl parseFunction();
    ast::StatementValue parseExpressionStmt();
    ast::IfStmt parseIfStmt();
    ast::ForStmt parseForStmt();
    ast::WhileStmt parseWhileStmt();
    ast::OnStmt parseOnStmt();
    ast::ReturnStmt parseReturnStmt();

    template <typename ArgType, typename ParseItem>
    std::vector<ArgType> parseParenthesisList(ParseItem parseArg) {
        consumeToken(token::Kind::LParen, "Argument lists must start with '('.");

        skipNewlines();

        std::vector<ArgType> args;

        if (check(token::Kind::RParen)) {
            consumeToken(token::Kind::RParen, "Expected ')' after argument list.");
            return args;
        }

        while (true) {
            args.push_back(parseArg());

            skipNewlines();

            if (!check(token::Kind::Comma)) { break; }
            consumeToken(token::Kind::Comma, "Arguments must be delimited with ','.");

            skipNewlines();
        }

        consumeToken(token::Kind::RParen, "Expected ')' after argument list.");

        return args;
    }

    // Pratt parsing
    struct BindingPower {
        int left;
        int right;
    };
    const BindingPower m_postfix = BindingPower{100, 101};
    const BindingPower m_prefix = BindingPower{81, 80};

    const std::unordered_map<token::Kind, BindingPower> m_postfixBp = {
        {token::Kind::OneIncrement, m_postfix},
        {token::Kind::OneDecrement, m_postfix},
        {token::Kind::LParen, m_postfix},
        {token::Kind::LBracket, m_postfix},
        {token::Kind::Dot, m_postfix},
    };
    const std::unordered_map<token::Kind, BindingPower> m_prefixBp = {
        {token::Kind::OneIncrement, m_prefix},
        {token::Kind::OneDecrement, m_prefix},
        {token::Kind::Not, m_prefix},
        {token::Kind::Plus, m_prefix},
        {token::Kind::Minus, m_prefix},
    };
    const std::unordered_map<token::Kind, BindingPower> m_infixBp = {
        {token::Kind::Power, BindingPower{91, 90}},
        {token::Kind::Star, BindingPower{60, 61}},
        {token::Kind::Slash, BindingPower{60, 61}},
        {token::Kind::Percent, BindingPower{60, 61}},
        {token::Kind::Plus, BindingPower{50, 51}},
        {token::Kind::Minus, BindingPower{50, 51}},
        {token::Kind::DoubleDot, BindingPower{45, 46}},
        {token::Kind::Less, BindingPower{40, 41}},
        {token::Kind::LEQ, BindingPower{40, 41}},
        {token::Kind::ExitCollision, BindingPower{40, 41}},
        {token::Kind::EnterCollision, BindingPower{40, 41}},
        {token::Kind::GEQ, BindingPower{40, 41}},
        {token::Kind::More, BindingPower{40, 41}},
        {token::Kind::EQ, BindingPower{30, 31}},
        {token::Kind::NEQ, BindingPower{30, 31}},
        {token::Kind::And, BindingPower{20, 21}},
        {token::Kind::Or, BindingPower{10, 11}},
        {token::Kind::Assign, BindingPower{1, 0}},
        {token::Kind::AddAssign, BindingPower{1, 0}},
        {token::Kind::SubAssign, BindingPower{1, 0}},
        {token::Kind::MulAssign, BindingPower{1, 0}},
        {token::Kind::DivAssign, BindingPower{1, 0}},
        {token::Kind::ModAssign, BindingPower{1, 0}},
    };

    ast::ExpressionPtr parseExpression(const int minBp = 0);
    ast::ExpressionPtr parsePrefix();
    ast::ExpressionPtr parsePostfix(ast::ExpressionPtr expression);
    ast::ExpressionPtr parseRange(ast::ExpressionPtr expression, const int minBp);
    ast::ExpressionPtr parsePrimary();
    ast::ExpressionPtr parseList();
    ast::ExpressionPtr parseDict();
};