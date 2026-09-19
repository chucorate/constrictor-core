#include <vector>
#include <string>
#include <variant>
#include <iostream>
#include <optional>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>

#include "frontend/tokens.hpp"
#include "frontend/parser.hpp"


Parser::Parser(const std::vector<Token> &tokens) :
    tokens(tokens), n_tokens(tokens.size()), current(0) {
        const std::size_t eof_occurrences = std::count_if(tokens.begin(), tokens.end(), [](const Token& token) {
            return token.kind == TokenKind::EndOfFile;
        });

        if (eof_occurrences == 0) {
            throw std::invalid_argument("Token list must include an EOF token in order to begin parsing.");
        } else if (eof_occurrences > 1) {
            throw std::invalid_argument("Token list must have exactly one EOF token in order to begin parsing.");
        } else if (tokens[n_tokens-1].kind != TokenKind::EndOfFile) {
            throw std::invalid_argument("EOF token must be at the end of the token list.");
        }
    }


AST::Root& Parser::get_root(){
    return this->root;
}


const AST::Root& Parser::get_root() const{
    return this->root;
}


const std::vector<ParseError>& Parser::get_errors() const{
    return this->errors;
}


// Helpers


const Token& Parser::peek_token(std::size_t offset) const {
    std::size_t pos = current + offset;
    if (pos >= n_tokens) return this->tokens.back(); 
    return this->tokens[pos];
}


const Token& Parser::consume_token(
    TokenKind token_kind,
    std::string error_message
) {
    // TODO: Improve error messages's span across all parser functions
    if (!check(token_kind)) {
        throw ParseError{error_message, AST::Span{current, current+1}};  
    }

    return this->tokens[current++];
}


inline bool Parser::check(TokenKind token_kind, std::size_t offset) const {
    return peek_token(offset).kind == token_kind;
}


inline bool Parser::is_declaration_starter() const {
    const TokenKind kind = peek_token().kind;
    if (
        kind == TokenKind::IntType ||
        kind == TokenKind::FloatType ||
        kind == TokenKind::StringType ||
        kind == TokenKind::BoolType ||
        kind == TokenKind::ListType ||
        kind == TokenKind::DictType ||
        kind == TokenKind::IDType ||
        kind == TokenKind::GroupIDType ||
        kind == TokenKind::ControlIDType ||
        kind == TokenKind::ItemIDType ||
        kind == TokenKind::TimerIDType ||
        kind == TokenKind::BlockIDType
    ) return true;

    return (
        kind == TokenKind::Identifier && check(TokenKind::Identifier, 1)
    );
}


inline bool Parser::is_assignment_operator(TokenKind kind) const {
    return (
        kind == TokenKind::Assign ||
        kind == TokenKind::AddAssign ||
        kind == TokenKind::SubAssign ||
        kind == TokenKind::MulAssign ||
        kind == TokenKind::DivAssign ||
        kind == TokenKind::ModAssign
    );
}


inline bool Parser::is_end_of_stmt(std::size_t offset) const {
    const TokenKind kind = peek_token(offset).kind;
    return (
        kind == TokenKind::Newline ||
        kind == TokenKind::Semicolon ||
        kind == TokenKind::SimpleComment
    );
}


inline bool Parser::is_function_starter() const {
    return peek_token().kind == TokenKind::Function;
}


inline bool Parser::is_expression_starter() const {
    const TokenKind kind = peek_token().kind;
    return (
        kind == TokenKind::Identifier ||
        kind == TokenKind::Integer ||
        kind == TokenKind::Float ||
        kind == TokenKind::String ||
        kind == TokenKind::True ||
        kind == TokenKind::False ||
        kind == TokenKind::LParen ||
        kind == TokenKind::LBracket ||
        kind == TokenKind::LBrace ||
        kind == TokenKind::Not ||
        kind == TokenKind::Minus ||
        kind == TokenKind::Plus ||
        kind == TokenKind::OneIncrement ||
        kind == TokenKind::OneDecrement
    );
}


inline bool Parser::is_lvalue(AST::Expression &expression) const {
    return (
        std::holds_alternative<AST::MemberExpr>(expression.value) ||
        std::holds_alternative<AST::IdentifierExpr>(expression.value)
    );
}


inline void Parser::consume_end_of_stmt() {
    if (check(TokenKind::Semicolon)) {
        consume_token(TokenKind::Semicolon, "Expected ';'.");
        skip_newlines();
        return;
    }
    if (check(TokenKind::EndOfFile)) {
        consume_token(TokenKind::EndOfFile, "End of file.");
        return;
    }
    consume_token(
        TokenKind::Newline, "Expected newline or ';' after statement."
    );
    skip_newlines();
}


inline void Parser::skip_newlines() {
    while (check(TokenKind::Newline) || check(TokenKind::SimpleComment)) {
        if (check(TokenKind::Newline)) {
            consume_token(TokenKind::Newline, "Expected newline.");
        } else {
            // TODO: Capture comments so they appear on the output level string
            consume_token(TokenKind::SimpleComment, "Expected comment.");
        }
    }
}


// Parsing


bool Parser::parse() {
    // TODO: Add multiple error handling
    try {
        while (!check(TokenKind::EndOfFile)) {
            skip_newlines();
            if (check(TokenKind::EndOfFile)) break;
        
            root.statements.push_back(parse_statement());
        }
    } catch (const ParseError& error) {
        errors.push_back(error);
        
        std::cerr << "Parsing error: " << error.message << std::endl;

        auto [start, end] = error.span;
        end = std::min(error.span.end_token, tokens.size());
        
        for (std::size_t i = start; i < end; i++) {
            const Token& token = tokens[i];
            std::cerr << "Parse error at token " << token.raw_text
            << ", line " << token.src_pos.line;
        }
    }

    return errors.empty();
}


AST::StatementPtr Parser::parse_statement(AST::StatementContext context) {
    const std::size_t start_token = this->current;

    std::vector<AST::Annotation> annotations = parse_annotations();

    AST::StatementValue value = parse_statement_value(context);

    return std::make_unique<AST::Statement>(
        AST::Statement{
            std::move(annotations), 
            std::move(value), 
            context,
            AST::Span{start_token, current}
        }
    );
}


AST::StatementValue Parser::parse_statement_value(AST::StatementContext context) {
    if (check(TokenKind::If)) return parse_if_stmt();
    if (check(TokenKind::For)) return parse_for_stmt();
    if (check(TokenKind::While)) return parse_while_stmt();
    if (check(TokenKind::On)) return parse_on_stmt();

    if (check(TokenKind::Return)) {
        AST::ReturnStmt statement = parse_return_stmt();
        consume_end_of_stmt();
        return statement;
    }

    if (is_function_starter()) {
        if (context != AST::StatementContext::TopLevel) {
            throw ParseError{
                "Function declarations are only allowed at the top level.",
                AST::Span{current, current+1}
            };
        }
        return parse_function();
    }

    if (is_declaration_starter()) {
        AST::VariableDecl statement = parse_declaration();
        consume_end_of_stmt();
        return statement;
    }
    
    if (check(TokenKind::Ref)) {
        AST::ReferenceDecl statement = parse_reference();
        consume_end_of_stmt();
        return statement;
    }

    if (is_expression_starter()) {
        AST::StatementValue statement = parse_expression_stmt();
        consume_end_of_stmt();
        return statement;
    }

    throw ParseError{"Expected a statement.", AST::Span{current, current+1}};
}


std::vector<AST::Annotation> Parser::parse_annotations() {
    std::vector<AST::Annotation> annotations;
    
    while (check(TokenKind::Annotation)) {
        AST::Annotation annotation;

        consume_token(TokenKind::Annotation, "Expected '@'.");
        Token annotation_token = consume_token(
            TokenKind::Identifier, "Expected an annotation name after '@'."
        );

        std::vector<AST::CallArg> args;

        if (check(TokenKind::LParen)) args = parse_call_args();

        annotations.push_back(AST::Annotation{
            annotation_token, std::move(args)
        });
        consume_end_of_stmt();
    }

    return annotations;
}


std::vector<AST::CallArg> Parser::parse_call_args() {
    return parse_parenthesized_list<AST::CallArg>([this]() {
        std::optional<Token> name;

        if (check(TokenKind::Identifier) && check(TokenKind::Assign, 1)) {
            name = consume_token(
                TokenKind::Identifier, 
                "Expected argument name identifier."
            );
            consume_token(
                TokenKind::Assign, "Expected '=' after argument assignment."
            );
        } 

        return AST::CallArg{std::move(name), parse_expression()};
    });
}


std::vector<AST::FuncArg> Parser::parse_func_args() {
    return parse_parenthesized_list<AST::FuncArg>([this]() {
        AST::Type type = parse_type();

        Token name = consume_token(
            TokenKind::Identifier, "Expected parameter name after parameter type."
        );

        AST::ExpressionPtr default_value = nullptr;

        if (check(TokenKind::Assign)) {
            consume_token(TokenKind::Assign, "Expected '='.");
            default_value = parse_expression();
        }

        return AST::FuncArg{std::move(type), name, std::move(default_value)};
    });
}


std::vector<AST::StatementPtr> Parser::parse_block() {
    skip_newlines();

    consume_token(TokenKind::LBrace, "Expected '{' before block.");

    std::vector<AST::StatementPtr> body;
    skip_newlines();

    while (!check(TokenKind::RBrace) && !check(TokenKind::EndOfFile)) {
        body.push_back(parse_statement(AST::StatementContext::Block));
        skip_newlines();
    }

    consume_token(TokenKind::RBrace, "Expected '}' after block.");

    return body;
}


// Declarations & assignments


AST::VariableDecl Parser::parse_declaration() {
    AST::Type type = parse_type();

    const Token name = consume_token(
        TokenKind::Identifier, "Expected variable name after type."
    );

    AST::ExpressionPtr init = nullptr;

    if (check(TokenKind::Assign)) {
        consume_token(TokenKind::Assign, "Expected '=' after variable name.");
        init = parse_expression();
    }

    return AST::VariableDecl{name, std::move(type), std::move(init)};
}


AST::Type Parser::parse_type() {
    if (!(is_declaration_starter() || check(TokenKind::Identifier))) {
        throw ParseError{"Expected type.", AST::Span{current, current+1}};
    }

    AST::Type type;
    type.base = this->tokens[current++];

    if (check(TokenKind::LBracket)) {
        consume_token(TokenKind::LBracket, "Expected '[' character for subtype declaration.");

        type.subtypes.push_back(parse_type());

        while (check(TokenKind::Comma)) {
            consume_token(TokenKind::Comma, "Expected a comma for listing multiple types.");
            skip_newlines();

            type.subtypes.push_back(parse_type());
        }

        skip_newlines();

        consume_token(TokenKind::RBracket, "Expected ']' character after declaring a list of types.");
    }

    if (check(TokenKind::Less)) {
        consume_token(TokenKind::Less, "Expected '<' character for type value assignments.");

        skip_newlines();
        if (check(TokenKind::Integer)) {
            type.value = parse_primary();
        } else {
            // TODO: Generalize later if necessary
            throw ParseError{
                "Type value assignments can only be integer literals.",
                AST::Span{current, current+1}
            };
        }
        skip_newlines();
        
        consume_token(TokenKind::More, "Expected '>' character after assignment a type value.");
    }

    return type;
}


AST::ReferenceDecl Parser::parse_reference() {
    consume_token(TokenKind::Ref, "Expected ref keyword.");

    const Token name = consume_token(
        TokenKind::Identifier, "Expected reference name after ref keyword."
    );

    consume_token(TokenKind::Assign, "Expected '=' after reference name.");

    AST::ExpressionPtr reference = parse_expression();
    if (!is_lvalue(*reference)) {
        throw ParseError{
            "Expression is not referenceable.", AST::Span{current, current+1}
        };
    }

    return AST::ReferenceDecl{name, std::move(reference)};
}


AST::StatementValue Parser::parse_expression_stmt() {
    return AST::ExpressionStmt{parse_expression()};
}


// Functions


AST::FunctionDecl Parser::parse_function() {
    consume_token(
        TokenKind::Function, "Expected 'function' keyword for function initialization."
    );
    
    Token name = consume_token(
        TokenKind::Identifier, "Expected function name identifier."
    );

    std::vector<AST::FuncArg> args = parse_func_args();

    skip_newlines();

    AST::Type return_type;

    // Void types may be declared optionally with '->', everything else needs it
    if (check(TokenKind::FuncTypeDecl)) {
        consume_token(TokenKind::FuncTypeDecl, "Expected an '->' operator for type declaration.");

        return_type = (check(TokenKind::Void)) ?
            AST::Type{consume_token(TokenKind::Void, "Expected 'void' type.")} :
            parse_type();

    } else {
        return_type = AST::Type{
            Token{"void", TokenKind::Void, SourcePosition{1,0}} // TODO: Add proper position if needed
        };
    }
    
    std::vector<AST::StatementPtr> body = parse_block();
    
    return AST::FunctionDecl{std::move(return_type), name, std::move(args), std::move(body)};
}


// Keywords


AST::IfStmt Parser::parse_if_stmt() {
    consume_token(TokenKind::If, "Expected 'if' keyword.");

    AST::ExpressionPtr condition = parse_expression();
    std::vector<AST::StatementPtr> if_body = parse_block();

    skip_newlines();

    std::vector<AST::StatementPtr> else_body;

    if (check(TokenKind::Else)) {
        consume_token(TokenKind::Else, "Expected 'else' keyword.");

        skip_newlines();

        if (check(TokenKind::If)) {
            const std::size_t start_token = this->current;

            AST::IfStmt nested_if = parse_if_stmt();

            auto nested_statement = std::make_unique<AST::Statement>(
                AST::Statement{
                    {}, 
                    std::move(nested_if), 
                    AST::StatementContext::Block,
                    AST::Span{start_token, current}
                }
            );

            else_body.push_back(std::move(nested_statement));

        } else {
            else_body = parse_block();
        }
    }

    return AST::IfStmt{
        std::move(condition), std::move(if_body), std::move(else_body)
    };
}


AST::ForStmt Parser::parse_for_stmt() {
    consume_token(TokenKind::For, "Expected 'for' keyword.");

    const Token variable = consume_token(
        TokenKind::Identifier, "Expected iteration variable after 'for' keyword."
    );

    consume_token(TokenKind::In, "Expected 'in' keyword after iteration variable.");

    AST::ExpressionPtr iterable = parse_expression();
    std::vector<AST::StatementPtr> body = parse_block();

    return AST::ForStmt{variable, std::move(iterable), std::move(body)};
}


AST::WhileStmt Parser::parse_while_stmt() {
    consume_token(TokenKind::While, "Expected 'while' keyword.");

    AST::ExpressionPtr condition = parse_expression();
    std::vector<AST::StatementPtr> body = parse_block();

    return AST::WhileStmt{std::move(condition), std::move(body)};
}


AST::OnStmt Parser::parse_on_stmt() {
    consume_token(TokenKind::On, "Expected 'on' keyword.");

    AST::ExpressionPtr event = parse_expression();
    std::vector<AST::StatementPtr> body = parse_block();

    return AST::OnStmt{std::move(event), std::move(body)};
}


AST::ReturnStmt Parser::parse_return_stmt() {
    consume_token(TokenKind::Return, "Expected 'return' keyword.");

    AST::ExpressionPtr return_value = nullptr;

    if (!is_end_of_stmt()) return_value = parse_expression();

    return AST::ReturnStmt{std::move(return_value)};
}


// Expressions


AST::ExpressionPtr Parser::parse_expression(const int min_bp) {
    AST::ExpressionPtr left = parse_prefix();

    while (true) {
        const TokenKind kind = peek_token().kind;

        if (postfix_bp.count(kind) > 0) {
            left = parse_postfix(std::move(left));
            continue;
        }

        const auto it = infix_bp.find(kind);
        if (it == infix_bp.end()) break;
        const auto [left_bp, right_bp] = it->second;

        if (left_bp < min_bp) break;
        
        if (kind == TokenKind::DoubleDot) {
            left = parse_range(std::move(left), right_bp);
            continue;
        };

        const bool is_assignment = is_assignment_operator(kind);

        if (is_assignment && !is_lvalue(*left)) {
            throw ParseError{
                "Expression is not assignable.", AST::Span{current, current+1}
            };
        }

        const std::size_t start_token = left->span.start_token;

        const Token operator_token = tokens[current++];
        AST::ExpressionPtr right = parse_expression(right_bp);

        const std::size_t end_token = right->span.end_token;

        if (is_assignment) {
            left = AST::add_expression(
                AST::AssignmentExpr{std::move(left), operator_token, std::move(right)},
                AST::Span{start_token, end_token}
            );
        } else {
            left = AST::add_expression(
                AST::BinaryExpr{std::move(left), operator_token, std::move(right)},
                AST::Span{start_token, end_token}
            );
        }
    }

    return left;
}


AST::ExpressionPtr Parser::parse_range(AST::ExpressionPtr expression, const int min_bp) {
    const std::size_t start_token = expression->span.start_token;

    consume_token(TokenKind::DoubleDot, "Expected '..'.");

    AST::ExpressionPtr end = parse_expression(min_bp);

    AST::ExpressionPtr step = nullptr;

    if (check(TokenKind::DoubleDot)) {
        consume_token(TokenKind::DoubleDot, "Expected '..'.");
        step = parse_expression(min_bp);
    }

    if (check(TokenKind::DoubleDot)) {
        throw ParseError{
            "Range expressions can contain at most a start, end, and step.",
            AST::Span{current, current + 1}
        };
    }

    return AST::add_expression(
        AST::RangeExpr{std::move(expression), std::move(end), std::move(step)},
        AST::Span{start_token, current}
    );
}


AST::ExpressionPtr Parser::parse_prefix() {
    const TokenKind kind = peek_token().kind;

    const auto it = prefix_bp.find(kind);
    if (it == prefix_bp.end()) return parse_primary();

    const std::size_t start = current;

    const Token operator_token = this->tokens[current++];
    const auto [left_bp, right_bp] = it->second;

    if (kind == TokenKind::OneIncrement || kind == TokenKind::OneDecrement) {
        AST::ExpressionPtr target = parse_expression(right_bp);
        if (!is_lvalue(*target)) {
            throw ParseError{"Expression is not assignable.", AST::Span{start, current}};
        }

        return AST::add_expression(
            AST::UpdateExpr{
                std::move(target), operator_token, AST::UpdateOrder::Prefix
            },
            AST::Span{start, current}
        );
    }

    return AST::add_expression(
        AST::UnaryExpr{parse_expression(right_bp), operator_token},
        AST::Span{start, current}
    );
}


AST::ExpressionPtr Parser::parse_postfix(AST::ExpressionPtr expression) {
    const std::size_t start = expression->span.start_token;

    if (check(TokenKind::LParen)) {
        std::vector<AST::CallArg> args = parse_call_args();
        return AST::add_expression(
            AST::CallExpr{std::move(expression), std::move(args)},
            AST::Span{start, current}
        );
    }

    if (check(TokenKind::LBracket)) {
        consume_token(TokenKind::LBracket, "Expected '['.");

        skip_newlines();
        AST::ExpressionPtr index = parse_expression();
        skip_newlines();
    
        consume_token(TokenKind::RBracket, "Expected ']'.");

        return AST::add_expression(
            AST::IndexExpr{std::move(expression), std::move(index)},
            AST::Span{start, current}
        );
    }

    if (check(TokenKind::Dot)) {
        consume_token(TokenKind::Dot, "Expected '.'.");
        Token member = consume_token(
            TokenKind::Identifier, "Expected identifier after '.'."
        );
        return AST::add_expression(
            AST::MemberExpr{std::move(expression), member},
            AST::Span{start, current}
        );
    }

    if (check(TokenKind::OneIncrement) || check(TokenKind::OneDecrement)) {
        if (!is_lvalue(*expression)) {
            throw ParseError{"Expression is not assignable.", AST::Span{start, current}};
        }

        const Token operator_token = tokens[current++];

        return AST::add_expression(
            AST::UpdateExpr{
                std::move(expression),
                operator_token, 
                AST::UpdateOrder::Postfix,
            },
            AST::Span{start, current}
        );
    }

    throw ParseError{"Invalid postfix token.", AST::Span{current, current+1}};
}


AST::ExpressionPtr Parser::parse_list() {
    const std::size_t start = current;

    consume_token(TokenKind:: LBracket, "List expressions must be initialized with '['.");
    skip_newlines();

    if (check(TokenKind::RBracket)) {
        consume_token(TokenKind::RBracket, "List expressions must end with ']'.");
        return AST::add_expression(AST::ListExpr{});
    }

    AST::ExpressionPtr initial_expr = parse_expression();
    skip_newlines();

    if (check(TokenKind::Comma) || check(TokenKind::RBracket)) {
        AST::ListExpr list;
        list.values.push_back(std::move(initial_expr));

        while (check(TokenKind::Comma)) {
            consume_token(TokenKind::Comma, "Expected ','.");

            skip_newlines();
            list.values.push_back(parse_expression());
            skip_newlines();
        }

        consume_token(TokenKind::RBracket, "List expressions must end with ']'.");
        return AST::add_expression(std::move(list), AST::Span{start, current});
    } 
    
    if (check(TokenKind::For)) {
        consume_token(TokenKind::For, "List comprehensions must include the 'for' keyword.");
        skip_newlines();

        AST::ListComprehensionExpr list_comprehension;
        list_comprehension.expression = std::move(initial_expr);
        list_comprehension.variable = consume_token(
            TokenKind::Identifier, "An identifier must follow the 'for' keyword."
        );

        skip_newlines();
        consume_token(TokenKind::In, "The 'in' keyword must follow after the identifier.");
        skip_newlines();

        list_comprehension.iterable = parse_expression();
        skip_newlines();

        if (check(TokenKind::If)) {
            consume_token(TokenKind::If, "Expected 'if' keyword.");

            skip_newlines();
            list_comprehension.condition = parse_expression();
            skip_newlines();
        }

        consume_token(TokenKind::RBracket, "List expressions must end with ']'.");
        return AST::add_expression(std::move(list_comprehension), AST::Span{start, current});
    }

    throw ParseError{"Invalid expression while defining a list.", AST::Span{current, current+1}};
}


AST::ExpressionPtr Parser::parse_dict() {
    const std::size_t start = current;

    consume_token(TokenKind::LBrace, "Dict expressions must be initialized with '{'.");
    skip_newlines();

    AST::DictExpr dict;

    if (check(TokenKind::RBrace)) {
        consume_token(TokenKind::RBrace, "Dict expressions must end with '}'.");
        return AST::add_expression(std::move(dict), AST::Span{start, current});
    }

    while (true) {
        AST::ExpressionPtr key = parse_expression();

        skip_newlines();
        consume_token(TokenKind::Colon, "Expected ':' after dictionary key.");
        skip_newlines();

        AST::ExpressionPtr value = parse_expression();

        dict.entries.push_back(AST::DictEntry{std::move(key), std::move(value)});

        skip_newlines();

        if (!check(TokenKind::Comma)) break;
    
        consume_token(TokenKind::Comma, "Expected ',' between dictionary entries.");

        skip_newlines();
    }

    consume_token(TokenKind::RBrace, "Dict expressions must end with '}'.");

    return AST::add_expression(std::move(dict), AST::Span{start, current});
}


AST::ExpressionPtr Parser::parse_primary() {
    if (check(TokenKind::LParen)) {
        consume_token(TokenKind::LParen, "Expected '('.");
        skip_newlines();
        AST::ExpressionPtr expression = parse_expression();
        skip_newlines();
        consume_token(TokenKind::RParen, "Expected ')' after expression.");

        return expression;
    }

    const std::size_t start = current;

    if (check(TokenKind::LBracket)) return parse_list();

    if (check(TokenKind::LBrace)) return parse_dict();

    if (check(TokenKind::Identifier)) return AST::add_expression(
        AST::IdentifierExpr{
            consume_token(TokenKind::Identifier, "Expected identifier.")
        },
        AST::Span{start, current}
    );

    if (check(TokenKind::Integer)) {
        Token literal = consume_token(TokenKind::Integer, "Expected integer literal.");
        std::int64_t value;
        try {
            value = std::stoll(literal.raw_text);
        } catch (const std::invalid_argument&) {
            throw ParseError{"Invalid integer literal.", AST::Span{start, current}};
        } catch (const std::out_of_range&) {
            throw ParseError{"Integer literal is out of range.", AST::Span{start, current}};
        }

        return AST::add_expression(
            AST::IntegerLiteral{literal, value},
            AST::Span{start, current}
        );
    }
    
    if (check(TokenKind::Float)) {
        Token literal = consume_token(TokenKind::Float, "Expected float literal.");
        float value;
        try {
            value = std::stof(literal.raw_text);
        } catch (const std::invalid_argument&) {
            throw ParseError{"Invalid float literal.", AST::Span{start, current}};
        } catch (const std::out_of_range&) {
            throw ParseError{"Float literal is out of range.", AST::Span{start, current}};
        }

        return AST::add_expression(
            AST::FloatLiteral{literal, value},
            AST::Span{start, current}
        );
    }
    
    if (check(TokenKind::String)) {
        Token literal = consume_token(TokenKind::String, "Expected string literal.");
        return AST::add_expression(
            AST::StringLiteral{literal, literal.raw_text},
            AST::Span{start, current}
        );
    }
    
    if (check(TokenKind::True)) {
        Token literal = consume_token(TokenKind::True, "Expected bool literal.");
        return AST::add_expression(
            AST::BoolLiteral{literal, true},
            AST::Span{start, current}
        );
    }

    if (check(TokenKind::False)) {
        Token literal = consume_token(TokenKind::False, "Expected bool literal.");
        return AST::add_expression(
            AST::BoolLiteral{literal, false},
            AST::Span{start, current}
        );
    }

    throw ParseError{"Expected an expression.", AST::Span{current, current+1}};
}
