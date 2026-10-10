#pragma once
#include <string>
#include <vector>

#include "compiler/frontend/ast.hpp"
#include "compiler/frontend/tokens.hpp"


struct ParseError {
    std::string message;
    ast::Span span;
};


class Parser {
public:
    Parser(const std::vector<Token>& tokens);
    bool parse();
    ast::Root& getRoot();
    const ast::Root& getRoot() const;
    const std::vector<ParseError>& getErrors() const;

private:
    const std::vector<Token>& m_tokens;
    const std::size_t m_tokensAmount;
    std::size_t m_currentTokenPos;

    ast::Root m_root;
    std::vector<ParseError> m_errors;

    const Token& peekToken(std::size_t offset = 0) const;
    const Token& consumeToken(TokenKind tokenKind, std::string errorMessage);

    inline bool check(TokenKind tokenKind, std::size_t offset = 0) const;
    inline void consumeEndOfStmt();
    inline void skipNewlines();

    // Recursive descent

    inline bool isEndOfStmt(std::size_t offset = 0) const;
    inline bool isFunctionStarter() const;
    inline bool isDeclarationStarter() const;
    inline bool isAssignmentOperator(TokenKind kind) const;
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
        consumeToken(TokenKind::LParen, "Argument lists must start with '('.");

        skipNewlines();

        std::vector<ArgType> args;

        if (check(TokenKind::RParen)) {
            consumeToken(TokenKind::RParen, "Expected ')' after argument list.");
            return args;
        }

        while (true) {
            args.push_back(parseArg());

            skipNewlines();

            if (!check(TokenKind::Comma)) { break; }
            consumeToken(TokenKind::Comma, "Arguments must be delimited with ','.");

            skipNewlines();
        }

        consumeToken(TokenKind::RParen, "Expected ')' after argument list.");

        return args;
    }

    // Pratt parsing
    struct BindingPower {
        int left;
        int right;
    };
    const BindingPower m_postfix = BindingPower{100, 101};
    const BindingPower m_prefix = BindingPower{81, 80};

    const std::unordered_map<TokenKind, BindingPower> m_postfixBp = {
        {TokenKind::OneIncrement, m_postfix},
        {TokenKind::OneDecrement, m_postfix},
        {TokenKind::LParen, m_postfix},
        {TokenKind::LBracket, m_postfix},
        {TokenKind::Dot, m_postfix},
    };
    const std::unordered_map<TokenKind, BindingPower> m_prefixBp = {
        {TokenKind::OneIncrement, m_prefix},
        {TokenKind::OneDecrement, m_prefix},
        {TokenKind::Not, m_prefix},
        {TokenKind::Plus, m_prefix},
        {TokenKind::Minus, m_prefix},
    };
    const std::unordered_map<TokenKind, BindingPower> m_infixBp = {
        {TokenKind::Power, BindingPower{91, 90}},
        {TokenKind::Star, BindingPower{60, 61}},
        {TokenKind::Slash, BindingPower{60, 61}},
        {TokenKind::Percent, BindingPower{60, 61}},
        {TokenKind::Plus, BindingPower{50, 51}},
        {TokenKind::Minus, BindingPower{50, 51}},
        {TokenKind::DoubleDot, BindingPower{45, 46}},
        {TokenKind::Less, BindingPower{40, 41}},
        {TokenKind::LEQ, BindingPower{40, 41}},
        {TokenKind::ExitCollision, BindingPower{40, 41}},
        {TokenKind::EnterCollision, BindingPower{40, 41}},
        {TokenKind::GEQ, BindingPower{40, 41}},
        {TokenKind::More, BindingPower{40, 41}},
        {TokenKind::EQ, BindingPower{30, 31}},
        {TokenKind::NEQ, BindingPower{30, 31}},
        {TokenKind::And, BindingPower{20, 21}},
        {TokenKind::Or, BindingPower{10, 11}},
        {TokenKind::Assign, BindingPower{1, 0}},
        {TokenKind::AddAssign, BindingPower{1, 0}},
        {TokenKind::SubAssign, BindingPower{1, 0}},
        {TokenKind::MulAssign, BindingPower{1, 0}},
        {TokenKind::DivAssign, BindingPower{1, 0}},
        {TokenKind::ModAssign, BindingPower{1, 0}},
    };

    ast::ExpressionPtr parseExpression(const int minBp = 0);
    ast::ExpressionPtr parsePrefix();
    ast::ExpressionPtr parsePostfix(ast::ExpressionPtr expression);
    ast::ExpressionPtr parseRange(ast::ExpressionPtr expression, const int minBp);
    ast::ExpressionPtr parsePrimary();
    ast::ExpressionPtr parseList();
    ast::ExpressionPtr parseDict();
};