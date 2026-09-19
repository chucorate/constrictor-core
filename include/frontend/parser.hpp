#pragma once
#include <vector>
#include <string>

#include "frontend/tokens.hpp"
#include "frontend/ast.hpp"


struct ParseError {
    std::string message;
    AST::Span span;
};


class Parser {
public:
    Parser(const std::vector<Token> &tokens);
    bool parse();
    AST::Root &get_root();
    const AST::Root &get_root() const;
    const std::vector<ParseError> &get_errors() const;

private:
    const std::vector<Token> &tokens;
    const std::size_t n_tokens;
    std::size_t current;

    AST::Root root;
    std::vector<ParseError> errors;

    const Token& peek_token(std::size_t offset = 0) const;
    const Token& consume_token(TokenKind token_kind, std::string error_message);

    inline bool check(TokenKind token_kind, std::size_t offset = 0) const;
    inline void consume_end_of_stmt();
    inline void skip_newlines();

    // Recursive descent

    inline bool is_end_of_stmt(std::size_t offset = 0) const;
    inline bool is_function_starter() const;
    inline bool is_declaration_starter() const;
    inline bool is_assignment_operator(TokenKind kind) const;
    inline bool is_expression_starter() const;
    inline bool is_lvalue(AST::Expression &expression) const;

    AST::StatementPtr parse_statement(
        AST::StatementContext context = AST::StatementContext::TopLevel 
    );
    AST::StatementValue parse_statement_value(AST::StatementContext context);

    std::vector<AST::Annotation> parse_annotations();
    std::vector<AST::CallArg> parse_call_args();
    std::vector<AST::FuncArg> parse_func_args();
    std::vector<AST::StatementPtr> parse_block();

    AST::Type parse_type();
    AST::VariableDecl parse_declaration();
    AST::ReferenceDecl parse_reference();
    AST::FunctionDecl parse_function();
    AST::StatementValue parse_expression_stmt();
    AST::IfStmt parse_if_stmt();
    AST::ForStmt parse_for_stmt();
    AST::WhileStmt parse_while_stmt();
    AST::OnStmt parse_on_stmt();
    AST::ReturnStmt parse_return_stmt();

    template <typename ArgType, typename ParseItem>
    std::vector<ArgType> parse_parenthesized_list(ParseItem parse_arg) {
        consume_token(TokenKind::LParen, "Argument lists must start with '('.");

        skip_newlines();

        std::vector<ArgType> args;

        if (check(TokenKind::RParen)) {
            consume_token(TokenKind::RParen, "Expected ')' after argument list.");
            return args;
        }

        while (true) {
            args.push_back(parse_arg());

            skip_newlines();

            if (!check(TokenKind::Comma)) break;
            consume_token(TokenKind::Comma, "Arguments must be delimited with ','.");
            
            skip_newlines();
        }

        consume_token(TokenKind::RParen, "Expected ')' after argument list.");

        return args;
    }

    // Pratt parsing
    struct BindingPower{int left; int right;};
    BindingPower postfix = BindingPower{100, 101};
    BindingPower prefix = BindingPower{81, 80};
    const std::unordered_map<TokenKind, BindingPower> postfix_bp = {
        {TokenKind::OneIncrement, postfix},
        {TokenKind::OneDecrement, postfix},
        {TokenKind::LParen, postfix},
        {TokenKind::LBracket, postfix},
        {TokenKind::Dot, postfix},
    };
    const std::unordered_map<TokenKind, BindingPower> prefix_bp = {
        {TokenKind::OneIncrement, prefix},
        {TokenKind::OneDecrement, prefix},
        {TokenKind::Not, prefix},
        {TokenKind::Plus, prefix},
        {TokenKind::Minus, prefix},
    };
    const std::unordered_map<TokenKind, BindingPower> infix_bp = {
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

    AST::ExpressionPtr parse_expression(const int min_bp = 0);
    AST::ExpressionPtr parse_prefix();
    AST::ExpressionPtr parse_postfix(AST::ExpressionPtr expression);
    AST::ExpressionPtr parse_range(AST::ExpressionPtr expression, const int min_bp);
    AST::ExpressionPtr parse_primary();
    AST::ExpressionPtr parse_list();
    AST::ExpressionPtr parse_dict();
};