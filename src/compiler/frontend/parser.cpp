#include "compiler/frontend/parser.hpp"

#include <algorithm>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "compiler/frontend/tokens.hpp"


Parser::Parser(const std::vector<Token>& tokens)
    : m_tokens(tokens), m_tokensAmount(tokens.size()), m_currentTokenPos(0) {
    const std::size_t eofOccurrences =
        std::count_if(tokens.begin(), tokens.end(), [](const Token& token) {
            return token.kind == TokenKind::EndOfFile;
        });

    if (eofOccurrences == 0) {
        throw std::invalid_argument(
            "Token list must include an EOF token in order to begin parsing."
        );
    } else if (eofOccurrences > 1) {
        throw std::invalid_argument(
            "Token list must have exactly one EOF token in order to begin parsing."
        );
    } else if (tokens[m_tokensAmount - 1].kind != TokenKind::EndOfFile) {
        throw std::invalid_argument("EOF token must be at the end of the token list.");
    }
}


ast::Root& Parser::getRoot() {
    return m_root;
}


const ast::Root& Parser::getRoot() const {
    return m_root;
}


const std::vector<ParseError>& Parser::getErrors() const {
    return m_errors;
}


// Helpers


const Token& Parser::peekToken(std::size_t offset) const {
    std::size_t pos = m_currentTokenPos + offset;
    if (pos >= m_tokensAmount) { return m_tokens.back(); }
    return m_tokens[pos];
}


const Token& Parser::consumeToken(TokenKind tokenKind, std::string errorMessage) {
    // TODO: Improve error messages's span across all parser functions
    if (!check(tokenKind)) {
        throw ParseError{
            errorMessage, ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
        };
    }

    return m_tokens[m_currentTokenPos++];
}


inline bool Parser::check(TokenKind tokenKind, std::size_t offset) const {
    return peekToken(offset).kind == tokenKind;
}


inline bool Parser::isDeclarationStarter() const {
    const TokenKind kind = peekToken().kind;
    if (kind == TokenKind::IntType || kind == TokenKind::FloatType ||
        kind == TokenKind::StringType || kind == TokenKind::BoolType ||
        kind == TokenKind::ListType || kind == TokenKind::DictType ||
        kind == TokenKind::IDType || kind == TokenKind::GroupIDType ||
        kind == TokenKind::ControlIDType || kind == TokenKind::ItemIDType ||
        kind == TokenKind::TimerIDType || kind == TokenKind::BlockIDType) {
        return true;
    }

    return (kind == TokenKind::Identifier && check(TokenKind::Identifier, 1));
}


inline bool Parser::isAssignmentOperator(TokenKind kind) const {
    return (
        kind == TokenKind::Assign || kind == TokenKind::AddAssign ||
        kind == TokenKind::SubAssign || kind == TokenKind::MulAssign ||
        kind == TokenKind::DivAssign || kind == TokenKind::ModAssign
    );
}


inline bool Parser::isEndOfStmt(std::size_t offset) const {
    const TokenKind kind = peekToken(offset).kind;
    return (
        kind == TokenKind::Newline || kind == TokenKind::Semicolon ||
        kind == TokenKind::SimpleComment
    );
}


inline bool Parser::isFunctionStarter() const {
    return peekToken().kind == TokenKind::Function;
}


inline bool Parser::isExpressionStarter() const {
    const TokenKind kind = peekToken().kind;
    return (
        kind == TokenKind::Identifier || kind == TokenKind::Integer ||
        kind == TokenKind::Float || kind == TokenKind::String ||
        kind == TokenKind::True || kind == TokenKind::False ||
        kind == TokenKind::LParen || kind == TokenKind::LBracket ||
        kind == TokenKind::LBrace || kind == TokenKind::Not ||
        kind == TokenKind::Minus || kind == TokenKind::Plus ||
        kind == TokenKind::OneIncrement || kind == TokenKind::OneDecrement
    );
}


inline bool Parser::isLvalue(ast::Expression& expression) const {
    return (
        std::holds_alternative<ast::MemberExpr>(expression.value) ||
        std::holds_alternative<ast::IdentifierExpr>(expression.value)
    );
}


inline void Parser::consumeEndOfStmt() {
    if (check(TokenKind::Semicolon)) {
        consumeToken(TokenKind::Semicolon, "Expected ';'.");
        skipNewlines();
        return;
    }
    if (check(TokenKind::EndOfFile)) {
        consumeToken(TokenKind::EndOfFile, "End of file.");
        return;
    }
    consumeToken(TokenKind::Newline, "Expected newline or ';' after statement.");
    skipNewlines();
}


inline void Parser::skipNewlines() {
    while (check(TokenKind::Newline) || check(TokenKind::SimpleComment)) {
        if (check(TokenKind::Newline)) {
            consumeToken(TokenKind::Newline, "Expected newline.");
        } else {
            // TODO: Capture comments so they appear on the output level string
            consumeToken(TokenKind::SimpleComment, "Expected comment.");
        }
    }
}


// Parsing


bool Parser::parse() {
    // TODO: Add multiple error handling
    try {
        while (!check(TokenKind::EndOfFile)) {
            skipNewlines();
            if (check(TokenKind::EndOfFile)) { break; }

            m_root.statements.push_back(parseStatement());
        }
    } catch (const ParseError& error) {
        m_errors.push_back(error);

        std::cerr << "Parsing error: " << error.message << std::endl;

        auto [start, end] = error.span;
        end = std::min(error.span.endToken, m_tokens.size());

        for (std::size_t i = start; i < end; i++) {
            const Token& token = m_tokens[i];
            std::cerr << "Parse error at token " << token.rawText << ", line "
                      << token.srcPos.line;
        }
    }

    return m_errors.empty();
}


ast::StatementPtr Parser::parseStatement(ast::StatementContext context) {
    const std::size_t startToken = this->m_currentTokenPos;

    std::vector<ast::Annotation> annotations = parseAnnotations();

    ast::StatementValue value = parseStatementValue(context);

    return std::make_unique<ast::Statement>(ast::Statement{
        std::move(annotations),
        std::move(value),
        context,
        ast::Span{startToken, m_currentTokenPos}
    });
}


ast::StatementValue Parser::parseStatementValue(ast::StatementContext context) {
    if (check(TokenKind::If)) { return parseIfStmt(); }
    if (check(TokenKind::For)) { return parseForStmt(); }
    if (check(TokenKind::While)) { return parseWhileStmt(); }
    if (check(TokenKind::On)) { return parseOnStmt(); }

    if (check(TokenKind::Return)) {
        ast::ReturnStmt statement = parseReturnStmt();
        consumeEndOfStmt();
        return statement;
    }

    if (isFunctionStarter()) {
        if (context != ast::StatementContext::TopLevel) {
            throw ParseError{
                "Function declarations are only allowed at the top level.",
                ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
            };
        }
        return parseFunction();
    }

    if (isDeclarationStarter()) {
        ast::VariableDecl statement = parseDeclaration();
        consumeEndOfStmt();
        return statement;
    }

    if (check(TokenKind::Ref)) {
        ast::ReferenceDecl statement = parseReference();
        consumeEndOfStmt();
        return statement;
    }

    if (isExpressionStarter()) {
        ast::StatementValue statement = parseExpressionStmt();
        consumeEndOfStmt();
        return statement;
    }

    throw ParseError{
        "Expected a statement.", ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
    };
}


std::vector<ast::Annotation> Parser::parseAnnotations() {
    std::vector<ast::Annotation> annotations;

    while (check(TokenKind::Annotation)) {
        ast::Annotation annotation;

        consumeToken(TokenKind::Annotation, "Expected '@'.");
        Token annotationToken = consumeToken(
            TokenKind::Identifier, "Expected an annotation name after '@'."
        );

        std::vector<ast::CallArg> args;

        if (check(TokenKind::LParen)) { args = parseCallArgs(); }

        annotations.push_back(ast::Annotation{annotationToken, std::move(args)});
        consumeEndOfStmt();
    }

    return annotations;
}


std::vector<ast::CallArg> Parser::parseCallArgs() {
    return parseParenthesisList<ast::CallArg>([this]() {
        std::optional<Token> name;

        if (check(TokenKind::Identifier) && check(TokenKind::Assign, 1)) {
            name = consumeToken(
                TokenKind::Identifier, "Expected argument name identifier."
            );
            consumeToken(TokenKind::Assign, "Expected '=' after argument assignment.");
        }

        return ast::CallArg{std::move(name), parseExpression()};
    });
}


std::vector<ast::FuncArg> Parser::parseFuncArgs() {
    return parseParenthesisList<ast::FuncArg>([this]() {
        ast::Type type = parseType();

        Token name = consumeToken(
            TokenKind::Identifier, "Expected parameter name after parameter type."
        );

        ast::ExpressionPtr defaultValue = nullptr;

        if (check(TokenKind::Assign)) {
            consumeToken(TokenKind::Assign, "Expected '='.");
            defaultValue = parseExpression();
        }

        return ast::FuncArg{std::move(type), name, std::move(defaultValue)};
    });
}


std::vector<ast::StatementPtr> Parser::parseBlock() {
    skipNewlines();

    consumeToken(TokenKind::LBrace, "Expected '{' before block.");

    std::vector<ast::StatementPtr> body;
    skipNewlines();

    while (!check(TokenKind::RBrace) && !check(TokenKind::EndOfFile)) {
        body.push_back(parseStatement(ast::StatementContext::Block));
        skipNewlines();
    }

    consumeToken(TokenKind::RBrace, "Expected '}' after block.");

    return body;
}


// Declarations & assignments


ast::VariableDecl Parser::parseDeclaration() {
    ast::Type type = parseType();

    const Token name =
        consumeToken(TokenKind::Identifier, "Expected variable name after type.");

    ast::ExpressionPtr init = nullptr;

    if (check(TokenKind::Assign)) {
        consumeToken(TokenKind::Assign, "Expected '=' after variable name.");
        init = parseExpression();
    }

    return ast::VariableDecl{name, std::move(type), std::move(init)};
}


ast::Type Parser::parseType() {
    if (!(isDeclarationStarter() || check(TokenKind::Identifier))) {
        throw ParseError{
            "Expected type.", ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
        };
    }

    ast::Type type;
    type.base = m_tokens[m_currentTokenPos++];

    if (check(TokenKind::LBracket)) {
        consumeToken(
            TokenKind::LBracket, "Expected '[' character for subtype declaration."
        );

        type.subtypes.push_back(parseType());

        while (check(TokenKind::Comma)) {
            consumeToken(
                TokenKind::Comma, "Expected a comma for listing multiple types."
            );
            skipNewlines();

            type.subtypes.push_back(parseType());
        }

        skipNewlines();

        consumeToken(
            TokenKind::RBracket,
            "Expected ']' character after declaring a list of types."
        );
    }

    if (check(TokenKind::Less)) {
        consumeToken(
            TokenKind::Less, "Expected '<' character for type value assignments."
        );

        skipNewlines();
        if (check(TokenKind::Integer)) {
            type.value = parsePrimary();
        } else {
            // TODO: Generalize later if necessary
            throw ParseError{
                "Type value assignments can only be integer literals.",
                ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
            };
        }
        skipNewlines();

        consumeToken(
            TokenKind::More, "Expected '>' character after assignment a type value."
        );
    }

    return type;
}


ast::ReferenceDecl Parser::parseReference() {
    consumeToken(TokenKind::Ref, "Expected ref keyword.");

    const Token name = consumeToken(
        TokenKind::Identifier, "Expected reference name after ref keyword."
    );

    consumeToken(TokenKind::Assign, "Expected '=' after reference name.");

    ast::ExpressionPtr reference = parseExpression();
    if (!isLvalue(*reference)) {
        throw ParseError{
            "Expression is not referenceable.",
            ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
        };
    }

    return ast::ReferenceDecl{name, std::move(reference)};
}


ast::StatementValue Parser::parseExpressionStmt() {
    return ast::ExpressionStmt{parseExpression()};
}


// Functions


ast::FunctionDecl Parser::parseFunction() {
    consumeToken(
        TokenKind::Function, "Expected 'function' keyword for function initialization."
    );

    Token name =
        consumeToken(TokenKind::Identifier, "Expected function name identifier.");

    std::vector<ast::FuncArg> args = parseFuncArgs();

    skipNewlines();

    ast::Type returnType;

    // Void types may be declared optionally with '->', everything else needs it
    if (check(TokenKind::FuncTypeDecl)) {
        consumeToken(
            TokenKind::FuncTypeDecl, "Expected an '->' operator for type declaration."
        );

        returnType =
            (check(TokenKind::Void))
                ? ast::Type{consumeToken(TokenKind::Void, "Expected 'void' type.")}
                : parseType();

    } else {
        returnType = ast::Type{
            Token{
                "void", TokenKind::Void, source::Position{1, 0}
            }  // TODO: Add proper position if needed
        };
    }

    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::FunctionDecl{
        std::move(returnType), name, std::move(args), std::move(body)
    };
}


// Keywords


ast::IfStmt Parser::parseIfStmt() {
    consumeToken(TokenKind::If, "Expected 'if' keyword.");

    ast::ExpressionPtr condition = parseExpression();
    std::vector<ast::StatementPtr> ifBody = parseBlock();

    skipNewlines();

    std::vector<ast::StatementPtr> elseBody;

    if (check(TokenKind::Else)) {
        consumeToken(TokenKind::Else, "Expected 'else' keyword.");

        skipNewlines();

        if (check(TokenKind::If)) {
            const std::size_t startToken = this->m_currentTokenPos;

            ast::IfStmt nestedIf = parseIfStmt();

            auto nestedStatement = std::make_unique<ast::Statement>(ast::Statement{
                {},
                std::move(nestedIf),
                ast::StatementContext::Block,
                ast::Span{startToken, m_currentTokenPos}
            });

            elseBody.push_back(std::move(nestedStatement));

        } else {
            elseBody = parseBlock();
        }
    }

    return ast::IfStmt{std::move(condition), std::move(ifBody), std::move(elseBody)};
}


ast::ForStmt Parser::parseForStmt() {
    consumeToken(TokenKind::For, "Expected 'for' keyword.");

    const Token variable = consumeToken(
        TokenKind::Identifier, "Expected iteration variable after 'for' keyword."
    );

    consumeToken(TokenKind::In, "Expected 'in' keyword after iteration variable.");

    ast::ExpressionPtr iterable = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::ForStmt{variable, std::move(iterable), std::move(body)};
}


ast::WhileStmt Parser::parseWhileStmt() {
    consumeToken(TokenKind::While, "Expected 'while' keyword.");

    ast::ExpressionPtr condition = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::WhileStmt{std::move(condition), std::move(body)};
}


ast::OnStmt Parser::parseOnStmt() {
    consumeToken(TokenKind::On, "Expected 'on' keyword.");

    ast::ExpressionPtr event = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::OnStmt{std::move(event), std::move(body)};
}


ast::ReturnStmt Parser::parseReturnStmt() {
    consumeToken(TokenKind::Return, "Expected 'return' keyword.");

    ast::ExpressionPtr returnValue = nullptr;

    if (!isEndOfStmt()) { returnValue = parseExpression(); }

    return ast::ReturnStmt{std::move(returnValue)};
}


// Expressions


ast::ExpressionPtr Parser::parseExpression(const int minBp) {
    ast::ExpressionPtr left = parsePrefix();

    while (true) {
        const TokenKind kind = peekToken().kind;

        if (m_postfixBp.count(kind) > 0) {
            left = parsePostfix(std::move(left));
            continue;
        }

        const auto it = m_infixBp.find(kind);
        if (it == m_infixBp.end()) { break; }
        const auto [leftBp, rightBp] = it->second;

        if (leftBp < minBp) { break; }

        if (kind == TokenKind::DoubleDot) {
            left = parseRange(std::move(left), rightBp);
            continue;
        };

        const bool isAssignment = isAssignmentOperator(kind);

        if (isAssignment && !isLvalue(*left)) {
            throw ParseError{
                "Expression is not assignable.",
                ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
            };
        }

        const std::size_t startToken = left->span.startToken;

        const Token operatorToken = m_tokens[m_currentTokenPos++];
        ast::ExpressionPtr right = parseExpression(rightBp);

        const std::size_t endToken = right->span.endToken;

        if (isAssignment) {
            left = ast::addExpression(
                ast::AssignmentExpr{std::move(left), operatorToken, std::move(right)},
                ast::Span{startToken, endToken}
            );
        } else {
            left = ast::addExpression(
                ast::BinaryExpr{std::move(left), operatorToken, std::move(right)},
                ast::Span{startToken, endToken}
            );
        }
    }

    return left;
}


ast::ExpressionPtr Parser::parseRange(ast::ExpressionPtr expression, const int minBp) {
    const std::size_t startToken = expression->span.startToken;

    consumeToken(TokenKind::DoubleDot, "Expected '..'.");

    ast::ExpressionPtr end = parseExpression(minBp);

    ast::ExpressionPtr step = nullptr;

    if (check(TokenKind::DoubleDot)) {
        consumeToken(TokenKind::DoubleDot, "Expected '..'.");
        step = parseExpression(minBp);
    }

    if (check(TokenKind::DoubleDot)) {
        throw ParseError{
            "Range expressions can contain at most a start, end, and step.",
            ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
        };
    }

    return ast::addExpression(
        ast::RangeExpr{std::move(expression), std::move(end), std::move(step)},
        ast::Span{startToken, m_currentTokenPos}
    );
}


ast::ExpressionPtr Parser::parsePrefix() {
    const TokenKind kind = peekToken().kind;

    const auto it = m_prefixBp.find(kind);
    if (it == m_prefixBp.end()) { return parsePrimary(); }

    const std::size_t start = m_currentTokenPos;

    const Token operatorToken = this->m_tokens[m_currentTokenPos++];
    const auto [leftBp, rightBp] = it->second;

    if (kind == TokenKind::OneIncrement || kind == TokenKind::OneDecrement) {
        ast::ExpressionPtr target = parseExpression(rightBp);
        if (!isLvalue(*target)) {
            throw ParseError{
                "Expression is not assignable.", ast::Span{start, m_currentTokenPos}
            };
        }

        return ast::addExpression(
            ast::UpdateExpr{std::move(target), operatorToken, ast::UpdateOrder::Prefix},
            ast::Span{start, m_currentTokenPos}
        );
    }

    return ast::addExpression(
        ast::UnaryExpr{parseExpression(rightBp), operatorToken},
        ast::Span{start, m_currentTokenPos}
    );
}


ast::ExpressionPtr Parser::parsePostfix(ast::ExpressionPtr expression) {
    const std::size_t start = expression->span.startToken;

    if (check(TokenKind::LParen)) {
        std::vector<ast::CallArg> args = parseCallArgs();
        return ast::addExpression(
            ast::CallExpr{std::move(expression), std::move(args)},
            ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::LBracket)) {
        consumeToken(TokenKind::LBracket, "Expected '['.");

        skipNewlines();
        ast::ExpressionPtr index = parseExpression();
        skipNewlines();

        consumeToken(TokenKind::RBracket, "Expected ']'.");

        return ast::addExpression(
            ast::IndexExpr{std::move(expression), std::move(index)},
            ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::Dot)) {
        consumeToken(TokenKind::Dot, "Expected '.'.");
        Token member =
            consumeToken(TokenKind::Identifier, "Expected identifier after '.'.");
        return ast::addExpression(
            ast::MemberExpr{std::move(expression), member},
            ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::OneIncrement) || check(TokenKind::OneDecrement)) {
        if (!isLvalue(*expression)) {
            throw ParseError{
                "Expression is not assignable.", ast::Span{start, m_currentTokenPos}
            };
        }

        const Token operatorToken = m_tokens[m_currentTokenPos++];

        return ast::addExpression(
            ast::UpdateExpr{
                std::move(expression),
                operatorToken,
                ast::UpdateOrder::Postfix,
            },
            ast::Span{start, m_currentTokenPos}
        );
    }

    throw ParseError{
        "Invalid postfix token.", ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
    };
}


ast::ExpressionPtr Parser::parseList() {
    const std::size_t start = m_currentTokenPos;

    consumeToken(TokenKind::LBracket, "List expressions must be initialized with '['.");
    skipNewlines();

    if (check(TokenKind::RBracket)) {
        consumeToken(TokenKind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(ast::ListExpr{});
    }

    ast::ExpressionPtr initialExpr = parseExpression();
    skipNewlines();

    if (check(TokenKind::Comma) || check(TokenKind::RBracket)) {
        ast::ListExpr list;
        list.values.push_back(std::move(initialExpr));

        while (check(TokenKind::Comma)) {
            consumeToken(TokenKind::Comma, "Expected ','.");

            skipNewlines();
            list.values.push_back(parseExpression());
            skipNewlines();
        }

        consumeToken(TokenKind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(std::move(list), ast::Span{start, m_currentTokenPos});
    }

    if (check(TokenKind::For)) {
        consumeToken(
            TokenKind::For, "List comprehensions must include the 'for' keyword."
        );
        skipNewlines();

        ast::ListComprehensionExpr listComprehension;
        listComprehension.expression = std::move(initialExpr);
        listComprehension.variable = consumeToken(
            TokenKind::Identifier, "An identifier must follow the 'for' keyword."
        );

        skipNewlines();
        consumeToken(
            TokenKind::In, "The 'in' keyword must follow after the identifier."
        );
        skipNewlines();

        listComprehension.iterable = parseExpression();
        skipNewlines();

        if (check(TokenKind::If)) {
            consumeToken(TokenKind::If, "Expected 'if' keyword.");

            skipNewlines();
            listComprehension.condition = parseExpression();
            skipNewlines();
        }

        consumeToken(TokenKind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(
            std::move(listComprehension), ast::Span{start, m_currentTokenPos}
        );
    }

    throw ParseError{
        "Invalid expression while defining a list.",
        ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
    };
}


ast::ExpressionPtr Parser::parseDict() {
    const std::size_t start = m_currentTokenPos;

    consumeToken(TokenKind::LBrace, "Dict expressions must be initialized with '{'.");
    skipNewlines();

    ast::DictExpr dict;

    if (check(TokenKind::RBrace)) {
        consumeToken(TokenKind::RBrace, "Dict expressions must end with '}'.");
        return ast::addExpression(std::move(dict), ast::Span{start, m_currentTokenPos});
    }

    while (true) {
        ast::ExpressionPtr key = parseExpression();

        skipNewlines();
        consumeToken(TokenKind::Colon, "Expected ':' after dictionary key.");
        skipNewlines();

        ast::ExpressionPtr value = parseExpression();

        dict.entries.push_back(ast::DictEntry{std::move(key), std::move(value)});

        skipNewlines();

        if (!check(TokenKind::Comma)) { break; }

        consumeToken(TokenKind::Comma, "Expected ',' between dictionary entries.");

        skipNewlines();
    }

    consumeToken(TokenKind::RBrace, "Dict expressions must end with '}'.");

    return ast::addExpression(std::move(dict), ast::Span{start, m_currentTokenPos});
}


ast::ExpressionPtr Parser::parsePrimary() {
    if (check(TokenKind::LParen)) {
        consumeToken(TokenKind::LParen, "Expected '('.");
        skipNewlines();
        ast::ExpressionPtr expression = parseExpression();
        skipNewlines();
        consumeToken(TokenKind::RParen, "Expected ')' after expression.");

        return expression;
    }

    const std::size_t start = m_currentTokenPos;

    if (check(TokenKind::LBracket)) { return parseList(); }

    if (check(TokenKind::LBrace)) { return parseDict(); }

    if (check(TokenKind::Identifier)) {
        return ast::addExpression(
            ast::IdentifierExpr{
                consumeToken(TokenKind::Identifier, "Expected identifier.")
            },
            ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::Integer)) {
        Token literal = consumeToken(TokenKind::Integer, "Expected integer literal.");
        std::int64_t value;
        try {
            value = std::stoll(literal.rawText);
        } catch (const std::invalid_argument&) {
            throw ParseError{
                "Invalid integer literal.", ast::Span{start, m_currentTokenPos}
            };
        } catch (const std::out_of_range&) {
            throw ParseError{
                "Integer literal is out of range.", ast::Span{start, m_currentTokenPos}
            };
        }

        return ast::addExpression(
            ast::IntegerLiteral{literal, value}, ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::Float)) {
        Token literal = consumeToken(TokenKind::Float, "Expected float literal.");
        float value;
        try {
            value = std::stof(literal.rawText);
        } catch (const std::invalid_argument&) {
            throw ParseError{
                "Invalid float literal.", ast::Span{start, m_currentTokenPos}
            };
        } catch (const std::out_of_range&) {
            throw ParseError{
                "Float literal is out of range.", ast::Span{start, m_currentTokenPos}
            };
        }

        return ast::addExpression(
            ast::FloatLiteral{literal, value}, ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::String)) {
        Token literal = consumeToken(TokenKind::String, "Expected string literal.");
        return ast::addExpression(
            ast::StringLiteral{literal, literal.rawText},
            ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::True)) {
        Token literal = consumeToken(TokenKind::True, "Expected bool literal.");
        return ast::addExpression(
            ast::BoolLiteral{literal, true}, ast::Span{start, m_currentTokenPos}
        );
    }

    if (check(TokenKind::False)) {
        Token literal = consumeToken(TokenKind::False, "Expected bool literal.");
        return ast::addExpression(
            ast::BoolLiteral{literal, false}, ast::Span{start, m_currentTokenPos}
        );
    }

    throw ParseError{
        "Expected an expression.", ast::Span{m_currentTokenPos, m_currentTokenPos + 1}
    };
}
