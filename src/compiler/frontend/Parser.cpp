#include "Parser.hpp"

#include <format>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "../Errors.hpp"
#include "../Source.hpp"
#include "Tokens.hpp"


Parser::Parser(const token::Tokens& tokens, const SourceCode& source)
    : m_tokens(tokens), m_currentTokenPos(0), m_errors(source) {
    const std::size_t eofOccurrences = m_tokens.getEofOcurrences();

    if (eofOccurrences == 0) {
        throw std::invalid_argument(
            "Token list must include an EOF token in order to begin parsing."
        );
    } else if (eofOccurrences > 1) {
        throw std::invalid_argument(
            "Token list must have exactly one EOF token in order to begin parsing."
        );
    } else if (tokens[m_tokens.size() - 1].kind != token::Kind::EndOfFile) {
        throw std::invalid_argument("EOF token must be at the end of the token list.");
    }
}


ast::Root& Parser::getRoot() {
    return m_root;
}


const ast::Root& Parser::getRoot() const {
    return m_root;
}


const error::Handler& Parser::errors() const {
    return m_errors;
}


error::CompileError Parser::addError(
    std::string message, token::Span span, error::Details details
) {
    const auto [startToken, endToken] = span;

    source::Span sourceSpan{
        m_tokens[startToken].span.start, m_tokens[endToken - 1].span.end
    };

    return error::CompileError{
        .kind = error::ErrorKind::ParseError,
        .message = message,
        .errorIndicator =
            {
                .span = sourceSpan,
                .labelKind = error::LabelKind::Error,
                .message = std::move(details.errorIndicatorMessage),
            },
        .helpMessage = std::move(details.helpMessage),
        .helpIndicators = std::move(details.helpIndicators),
    };
}


// Helpers


const token::Token& Parser::peekToken(std::size_t offset) const {
    std::size_t pos = m_currentTokenPos + offset;
    if (pos >= m_tokens.size()) { return m_tokens.getLast(); }
    return m_tokens[pos];
}


const token::Token& Parser::consumeToken(
    token::Kind kind, std::string errorMessage, error::Details details
) {
    if (!check(kind)) {
        if (!details.errorIndicatorMessage.has_value()) {
            details.errorIndicatorMessage =
                std::format("Found {0}", token::kindCategory(peekToken().kind));
        }

        throw Parser::addError(
            errorMessage,
            token::Span{m_currentTokenPos, m_currentTokenPos + 1},
            std::move(details)
        );
    }

    return m_tokens[m_currentTokenPos++];
}


inline bool Parser::check(token::Kind kind, std::size_t offset) const {
    return peekToken(offset).kind == kind;
}


inline bool Parser::isDeclarationStarter() const {
    const token::Kind kind = peekToken().kind;
    if (kind == token::Kind::IntType || kind == token::Kind::FloatType ||
        kind == token::Kind::StringType || kind == token::Kind::BoolType ||
        kind == token::Kind::ListType || kind == token::Kind::DictType ||
        kind == token::Kind::IDType || kind == token::Kind::GroupIDType ||
        kind == token::Kind::ControlIDType || kind == token::Kind::ItemIDType ||
        kind == token::Kind::TimerIDType || kind == token::Kind::BlockIDType) {
        return true;
    }

    return (kind == token::Kind::Identifier && check(token::Kind::Identifier, 1));
}


inline bool Parser::isAssignmentOperator(token::Kind kind) const {
    return (
        kind == token::Kind::Assign || kind == token::Kind::AddAssign ||
        kind == token::Kind::SubAssign || kind == token::Kind::MulAssign ||
        kind == token::Kind::DivAssign || kind == token::Kind::ModAssign
    );
}


inline bool Parser::isEndOfStmt(std::size_t offset) const {
    const token::Kind kind = peekToken(offset).kind;
    return (
        kind == token::Kind::Newline || kind == token::Kind::Semicolon ||
        kind == token::Kind::SimpleComment
    );
}


inline bool Parser::isFunctionStarter() const {
    return peekToken().kind == token::Kind::Function;
}


inline bool Parser::isExpressionStarter() const {
    const token::Kind kind = peekToken().kind;
    return (
        kind == token::Kind::Identifier || kind == token::Kind::Integer ||
        kind == token::Kind::Float || kind == token::Kind::String ||
        kind == token::Kind::True || kind == token::Kind::False ||
        kind == token::Kind::LParen || kind == token::Kind::LBracket ||
        kind == token::Kind::LBrace || kind == token::Kind::Not ||
        kind == token::Kind::Minus || kind == token::Kind::Plus ||
        kind == token::Kind::OneIncrement || kind == token::Kind::OneDecrement
    );
}


inline bool Parser::isLvalue(ast::Expression& expression) const {
    return (
        std::holds_alternative<ast::MemberExpr>(expression.value) ||
        std::holds_alternative<ast::IdentifierExpr>(expression.value)
    );
}


inline void Parser::consumeEndOfStmt() {
    if (check(token::Kind::Semicolon)) {
        consumeToken(token::Kind::Semicolon, "Expected ';'.");
        skipNewlines();
        return;
    }
    if (check(token::Kind::EndOfFile)) {
        consumeToken(token::Kind::EndOfFile, "End of file.");
        return;
    }
    consumeToken(token::Kind::Newline, "Expected newline or ';' after statement.");
    skipNewlines();
}


inline void Parser::skipNewlines() {
    while (check(token::Kind::Newline) || check(token::Kind::SimpleComment)) {
        if (check(token::Kind::Newline)) {
            consumeToken(token::Kind::Newline, "Expected newline.");
        } else {
            // TODO: Capture comments so they appear on the output level string
            consumeToken(token::Kind::SimpleComment, "Expected comment.");
        }
    }
}


// Parsing


bool Parser::parse() {
    // TODO: Add multiple error handling
    try {
        while (!check(token::Kind::EndOfFile)) {
            skipNewlines();

            if (check(token::Kind::EndOfFile)) { break; }

            m_root.statements.push_back(parseStatement());
        }
    } catch (const error::CompileError& error) { m_errors.append(error); }

    return !m_errors.hasErrors();
}


ast::StatementPtr Parser::parseStatement(ast::StatementContext context) {
    const std::size_t startToken = this->m_currentTokenPos;

    std::vector<ast::Annotation> annotations = parseAnnotations();

    ast::StatementValue value = parseStatementValue(context);

    return std::make_unique<ast::Statement>(ast::Statement{
        std::move(annotations),
        std::move(value),
        context,
        token::Span{startToken, m_currentTokenPos}
    });
}


ast::StatementValue Parser::parseStatementValue(ast::StatementContext context) {
    if (check(token::Kind::If)) { return parseIfStmt(); }
    if (check(token::Kind::For)) { return parseForStmt(); }
    if (check(token::Kind::While)) { return parseWhileStmt(); }
    if (check(token::Kind::On)) { return parseOnStmt(); }

    if (check(token::Kind::Return)) {
        ast::ReturnStmt statement = parseReturnStmt();
        consumeEndOfStmt();
        return statement;
    }

    if (isFunctionStarter()) {
        if (context != ast::StatementContext::TopLevel) {
            throw Parser::addError(
                "Function declarations are only allowed at the top level.",
                token::Span{m_currentTokenPos, m_currentTokenPos + 1}
            );
        }
        return parseFunction();
    }

    if (isDeclarationStarter()) {
        ast::VariableDecl statement = parseDeclaration();
        consumeEndOfStmt();
        return statement;
    }

    if (check(token::Kind::Ref)) {
        ast::ReferenceDecl statement = parseReference();
        consumeEndOfStmt();
        return statement;
    }

    if (isExpressionStarter()) {
        ast::StatementValue statement = parseExpressionStmt();
        consumeEndOfStmt();
        return statement;
    }

    throw Parser::addError(
        "Expected a statement.", token::Span{m_currentTokenPos, m_currentTokenPos + 1}
    );
}


std::vector<ast::Annotation> Parser::parseAnnotations() {
    std::vector<ast::Annotation> annotations;

    while (check(token::Kind::Annotation)) {
        consumeToken(token::Kind::Annotation, "Expected '@'.");
        token::Token annotationToken = consumeToken(
            token::Kind::Identifier, "Expected an annotation name after '@'."
        );

        std::vector<ast::CallArg> args;

        if (check(token::Kind::LParen)) { args = parseCallArgs(); }

        annotations.push_back(ast::Annotation{annotationToken, std::move(args)});
        consumeEndOfStmt();
    }

    return annotations;
}


std::vector<ast::CallArg> Parser::parseCallArgs() {
    return parseParenthesisList<ast::CallArg>([this]() {
        if (!(check(token::Kind::Identifier) && check(token::Kind::Assign, 1))) {
            return ast::CallArg{std::nullopt, parseExpression()};
        }

        token::Token name =
            consumeToken(token::Kind::Identifier, "Expected argument name identifier.");

        consumeToken(token::Kind::Assign, "Expected '=' after argument assignment.");

        return ast::CallArg{std::move(name), parseExpression()};
    });
}


std::vector<ast::FuncArg> Parser::parseFuncArgs() {
    return parseParenthesisList<ast::FuncArg>([this]() {
        ast::Type type = parseType();

        token::Token name = consumeToken(
            token::Kind::Identifier, "Expected parameter name after parameter type."
        );

        ast::ExpressionPtr defaultValue = nullptr;

        if (check(token::Kind::Assign)) {
            consumeToken(token::Kind::Assign, "Expected '='.");
            defaultValue = parseExpression();
        }

        return ast::FuncArg{std::move(type), name, std::move(defaultValue)};
    });
}


std::vector<ast::StatementPtr> Parser::parseBlock() {
    skipNewlines();

    consumeToken(token::Kind::LBrace, "Expected '{' before block.");

    std::vector<ast::StatementPtr> body;
    skipNewlines();

    while (!check(token::Kind::RBrace) && !check(token::Kind::EndOfFile)) {
        body.push_back(parseStatement(ast::StatementContext::Block));
        skipNewlines();
    }

    consumeToken(token::Kind::RBrace, "Expected '}' after block.");

    return body;
}


// Declarations & assignments


ast::VariableDecl Parser::parseDeclaration() {
    ast::Type type = parseType();

    const token::Token name =
        consumeToken(token::Kind::Identifier, "Expected variable name after type.");

    ast::ExpressionPtr init = nullptr;

    if (check(token::Kind::Assign)) {
        consumeToken(token::Kind::Assign, "Expected '=' after variable name.");
        init = parseExpression();
    }

    return ast::VariableDecl{name, std::move(type), std::move(init)};
}


ast::Type Parser::parseType() {
    if (!(isDeclarationStarter() || check(token::Kind::Identifier))) {
        throw Parser::addError(
            "Expected type.", token::Span{m_currentTokenPos, m_currentTokenPos + 1}
        );
    }

    ast::Type type{m_tokens[m_currentTokenPos++]};

    if (check(token::Kind::LBracket)) {
        consumeToken(
            token::Kind::LBracket, "Expected '[' character for subtype declaration."
        );

        type.subtypes.push_back(parseType());

        while (check(token::Kind::Comma)) {
            consumeToken(
                token::Kind::Comma, "Expected a comma for listing multiple types."
            );
            skipNewlines();

            type.subtypes.push_back(parseType());
        }

        skipNewlines();

        consumeToken(
            token::Kind::RBracket,
            "Expected ']' character after declaring a list of types."
        );
    }

    if (check(token::Kind::Less)) {
        consumeToken(
            token::Kind::Less, "Expected '<' character for type value assignments."
        );

        skipNewlines();
        if (check(token::Kind::Integer)) {
            type.value = parsePrimary();
        } else {
            // TODO: Generalize later if necessary
            throw Parser::addError(
                "Type value assignments can only be integer literals.",
                token::Span{m_currentTokenPos, m_currentTokenPos + 1}
            );
        }
        skipNewlines();

        consumeToken(
            token::Kind::More, "Expected '>' character after assignment a type value."
        );
    }

    return type;
}


ast::ReferenceDecl Parser::parseReference() {
    consumeToken(token::Kind::Ref, "Expected ref keyword.");

    const token::Token name = consumeToken(
        token::Kind::Identifier, "Expected reference name after ref keyword."
    );

    consumeToken(token::Kind::Assign, "Expected '=' after reference name.");

    ast::ExpressionPtr reference = parseExpression();
    if (!isLvalue(*reference)) {
        throw Parser::addError(
            "Expression is not referenceable.",
            token::Span{m_currentTokenPos, m_currentTokenPos + 1}
        );
    }

    return ast::ReferenceDecl{name, std::move(reference)};
}


ast::StatementValue Parser::parseExpressionStmt() {
    return ast::ExpressionStmt{parseExpression()};
}


// Functions


ast::FunctionDecl Parser::parseFunction() {
    consumeToken(
        token::Kind::Function,
        "Expected 'function' keyword for function initialization."
    );

    token::Token name =
        consumeToken(token::Kind::Identifier, "Expected function name identifier.");

    std::vector<ast::FuncArg> args = parseFuncArgs();

    skipNewlines();

    // Void types may be declared optionally with '->', everything else needs it
    if (check(token::Kind::FuncTypeDecl)) {
        consumeToken(
            token::Kind::FuncTypeDecl, "Expected an '->' operator for type declaration."
        );

        ast::Type returnType =
            (check(token::Kind::Void))
                ? ast::Type{consumeToken(token::Kind::Void, "Expected 'void' type.")}
                : parseType();

        std::vector<ast::StatementPtr> body = parseBlock();
        return ast::FunctionDecl{
            std::move(returnType), name, std::move(args), std::move(body)
        };
    }

    ast::Type returnType = ast::Type{
        token::Token{
            "void", token::Kind::Void, source::Span{1, 0}
        }  // TODO: Add proper position if needed
    };

    std::vector<ast::StatementPtr> body = parseBlock();
    return ast::FunctionDecl{
        std::move(returnType), name, std::move(args), std::move(body)
    };
}


// Keywords


ast::IfStmt Parser::parseIfStmt() {
    consumeToken(token::Kind::If, "Expected 'if' keyword.");

    ast::ExpressionPtr condition = parseExpression();
    std::vector<ast::StatementPtr> ifBody = parseBlock();

    skipNewlines();

    std::vector<ast::StatementPtr> elseBody;

    if (check(token::Kind::Else)) {
        consumeToken(token::Kind::Else, "Expected 'else' keyword.");

        skipNewlines();

        if (check(token::Kind::If)) {
            const std::size_t startToken = this->m_currentTokenPos;

            ast::IfStmt nestedIf = parseIfStmt();

            auto nestedStatement = std::make_unique<ast::Statement>(ast::Statement{
                {},
                std::move(nestedIf),
                ast::StatementContext::Block,
                token::Span{startToken, m_currentTokenPos}
            });

            elseBody.push_back(std::move(nestedStatement));

        } else {
            elseBody = parseBlock();
        }
    }

    return ast::IfStmt{std::move(condition), std::move(ifBody), std::move(elseBody)};
}


ast::ForStmt Parser::parseForStmt() {
    consumeToken(token::Kind::For, "Expected 'for' keyword.");

    const token::Token variable = consumeToken(
        token::Kind::Identifier, "Expected iteration variable after 'for' keyword."
    );

    consumeToken(token::Kind::In, "Expected 'in' keyword after iteration variable.");

    ast::ExpressionPtr iterable = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::ForStmt{variable, std::move(iterable), std::move(body)};
}


ast::WhileStmt Parser::parseWhileStmt() {
    consumeToken(token::Kind::While, "Expected 'while' keyword.");

    ast::ExpressionPtr condition = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::WhileStmt{std::move(condition), std::move(body)};
}


ast::OnStmt Parser::parseOnStmt() {
    consumeToken(token::Kind::On, "Expected 'on' keyword.");

    ast::ExpressionPtr event = parseExpression();
    std::vector<ast::StatementPtr> body = parseBlock();

    return ast::OnStmt{std::move(event), std::move(body)};
}


ast::ReturnStmt Parser::parseReturnStmt() {
    consumeToken(token::Kind::Return, "Expected 'return' keyword.");

    ast::ExpressionPtr returnValue = nullptr;

    if (!isEndOfStmt()) { returnValue = parseExpression(); }

    return ast::ReturnStmt{std::move(returnValue)};
}


// Expressions


ast::ExpressionPtr Parser::parseExpression(const int minBp) {
    ast::ExpressionPtr left = parsePrefix();

    while (true) {
        const token::Kind kind = peekToken().kind;

        if (m_postfixBp.count(kind) > 0) {
            left = parsePostfix(std::move(left));
            continue;
        }

        const auto it = m_infixBp.find(kind);
        if (it == m_infixBp.end()) { break; }
        const auto [leftBp, rightBp] = it->second;

        if (leftBp < minBp) { break; }

        if (kind == token::Kind::DoubleDot) {
            left = parseRange(std::move(left), rightBp);
            continue;
        };

        const bool isAssignment = isAssignmentOperator(kind);

        if (isAssignment && !isLvalue(*left)) {
            throw Parser::addError(
                "Expression is not assignable.",
                token::Span{m_currentTokenPos, m_currentTokenPos + 1}
            );
        }

        const std::size_t startToken = left->span.startToken;

        const token::Token operatorToken = m_tokens[m_currentTokenPos++];
        ast::ExpressionPtr right = parseExpression(rightBp);

        const std::size_t endToken = right->span.endToken;

        if (isAssignment) {
            left = ast::addExpression(
                ast::AssignmentExpr{std::move(left), operatorToken, std::move(right)},
                token::Span{startToken, endToken}
            );
        } else {
            left = ast::addExpression(
                ast::BinaryExpr{std::move(left), operatorToken, std::move(right)},
                token::Span{startToken, endToken}
            );
        }
    }

    return left;
}


ast::ExpressionPtr Parser::parseRange(ast::ExpressionPtr expression, const int minBp) {
    const std::size_t startToken = expression->span.startToken;

    consumeToken(token::Kind::DoubleDot, "Expected '..'.");

    ast::ExpressionPtr end = parseExpression(minBp);

    ast::ExpressionPtr step = nullptr;

    if (check(token::Kind::DoubleDot)) {
        consumeToken(token::Kind::DoubleDot, "Expected '..'.");
        step = parseExpression(minBp);
    }

    if (check(token::Kind::DoubleDot)) {
        throw Parser::addError(
            "Range expressions can contain at most a start, end, and step.",
            token::Span{m_currentTokenPos, m_currentTokenPos + 1}
        );
    }

    return ast::addExpression(
        ast::RangeExpr{std::move(expression), std::move(end), std::move(step)},
        token::Span{startToken, m_currentTokenPos}
    );
}


ast::ExpressionPtr Parser::parsePrefix() {
    const token::Kind kind = peekToken().kind;

    const auto it = m_prefixBp.find(kind);
    if (it == m_prefixBp.end()) { return parsePrimary(); }

    const std::size_t start = m_currentTokenPos;

    const token::Token operatorToken = this->m_tokens[m_currentTokenPos++];
    const auto [leftBp, rightBp] = it->second;

    if (kind == token::Kind::OneIncrement || kind == token::Kind::OneDecrement) {
        ast::ExpressionPtr target = parseExpression(rightBp);
        if (!isLvalue(*target)) {
            throw Parser::addError(
                "Expression is not assignable.", token::Span{start, m_currentTokenPos}
            );
        }

        return ast::addExpression(
            ast::UpdateExpr{std::move(target), operatorToken, ast::UpdateOrder::Prefix},
            token::Span{start, m_currentTokenPos}
        );
    }

    return ast::addExpression(
        ast::UnaryExpr{parseExpression(rightBp), operatorToken},
        token::Span{start, m_currentTokenPos}
    );
}


ast::ExpressionPtr Parser::parsePostfix(ast::ExpressionPtr expression) {
    const std::size_t start = expression->span.startToken;

    if (check(token::Kind::LParen)) {
        std::vector<ast::CallArg> args = parseCallArgs();
        return ast::addExpression(
            ast::CallExpr{std::move(expression), std::move(args)},
            token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::LBracket)) {
        consumeToken(token::Kind::LBracket, "Expected '['.");

        skipNewlines();
        ast::ExpressionPtr index = parseExpression();
        skipNewlines();

        consumeToken(token::Kind::RBracket, "Expected ']'.");

        return ast::addExpression(
            ast::IndexExpr{std::move(expression), std::move(index)},
            token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::Dot)) {
        consumeToken(token::Kind::Dot, "Expected '.'.");
        token::Token member =
            consumeToken(token::Kind::Identifier, "Expected identifier after '.'.");
        return ast::addExpression(
            ast::MemberExpr{std::move(expression), member},
            token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::OneIncrement) || check(token::Kind::OneDecrement)) {
        if (!isLvalue(*expression)) {
            throw Parser::addError(
                "Expression is not assignable.", token::Span{start, m_currentTokenPos}
            );
        }

        const token::Token operatorToken = m_tokens[m_currentTokenPos++];

        return ast::addExpression(
            ast::UpdateExpr{
                std::move(expression),
                operatorToken,
                ast::UpdateOrder::Postfix,
            },
            token::Span{start, m_currentTokenPos}
        );
    }

    throw Parser::addError(
        "Invalid postfix token.", token::Span{m_currentTokenPos, m_currentTokenPos + 1}
    );
}


ast::ExpressionPtr Parser::parseList() {
    const std::size_t start = m_currentTokenPos;

    consumeToken(
        token::Kind::LBracket, "List expressions must be initialized with '['."
    );
    skipNewlines();

    if (check(token::Kind::RBracket)) {
        consumeToken(token::Kind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(ast::ListExpr{});
    }

    ast::ExpressionPtr initialExpr = parseExpression();
    skipNewlines();

    if (check(token::Kind::Comma) || check(token::Kind::RBracket)) {
        ast::ListExpr list;
        list.values.push_back(std::move(initialExpr));

        while (check(token::Kind::Comma)) {
            consumeToken(token::Kind::Comma, "Expected ','.");

            skipNewlines();
            list.values.push_back(parseExpression());
            skipNewlines();
        }

        consumeToken(token::Kind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(
            std::move(list), token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::For)) {
        consumeToken(
            token::Kind::For, "List comprehensions must include the 'for' keyword."
        );
        skipNewlines();

        ast::ListComprehensionExpr listComprehension{
            std::move(initialExpr),
            consumeToken(
                token::Kind::Identifier, "An identifier must follow the 'for' keyword."
            )
        };

        skipNewlines();
        consumeToken(
            token::Kind::In, "The 'in' keyword must follow after the identifier."
        );
        skipNewlines();

        listComprehension.iterable = parseExpression();
        skipNewlines();

        if (check(token::Kind::If)) {
            consumeToken(token::Kind::If, "Expected 'if' keyword.");

            skipNewlines();
            listComprehension.condition = parseExpression();
            skipNewlines();
        }

        consumeToken(token::Kind::RBracket, "List expressions must end with ']'.");
        return ast::addExpression(
            std::move(listComprehension), token::Span{start, m_currentTokenPos}
        );
    }

    throw Parser::addError(
        "Invalid expression while defining a list.",
        token::Span{m_currentTokenPos, m_currentTokenPos + 1}
    );
}


ast::ExpressionPtr Parser::parseDict() {
    const std::size_t start = m_currentTokenPos;

    consumeToken(token::Kind::LBrace, "Dict expressions must be initialized with '{'.");
    skipNewlines();

    ast::DictExpr dict;

    if (check(token::Kind::RBrace)) {
        consumeToken(token::Kind::RBrace, "Dict expressions must end with '}'.");
        return ast::addExpression(
            std::move(dict), token::Span{start, m_currentTokenPos}
        );
    }

    while (true) {
        ast::ExpressionPtr key = parseExpression();

        skipNewlines();
        consumeToken(token::Kind::Colon, "Expected ':' after dictionary key.");
        skipNewlines();

        ast::ExpressionPtr value = parseExpression();

        dict.entries.push_back(ast::DictEntry{std::move(key), std::move(value)});

        skipNewlines();

        if (!check(token::Kind::Comma)) { break; }

        consumeToken(token::Kind::Comma, "Expected ',' between dictionary entries.");

        skipNewlines();
    }

    consumeToken(token::Kind::RBrace, "Dict expressions must end with '}'.");

    return ast::addExpression(std::move(dict), token::Span{start, m_currentTokenPos});
}


ast::ExpressionPtr Parser::parsePrimary() {
    if (check(token::Kind::LParen)) {
        consumeToken(token::Kind::LParen, "Expected '('.");
        skipNewlines();
        ast::ExpressionPtr expression = parseExpression();
        skipNewlines();
        consumeToken(token::Kind::RParen, "Expected ')' after expression.");

        return expression;
    }

    const std::size_t start = m_currentTokenPos;

    if (check(token::Kind::LBracket)) { return parseList(); }

    if (check(token::Kind::LBrace)) { return parseDict(); }

    if (check(token::Kind::Identifier)) {
        return ast::addExpression(
            ast::IdentifierExpr{
                consumeToken(token::Kind::Identifier, "Expected identifier.")
            },
            token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::Integer)) {
        token::Token literal =
            consumeToken(token::Kind::Integer, "Expected integer literal.");
        std::int64_t value;
        try {
            value = std::stoll(literal.content);
        } catch (const std::invalid_argument&) {
            throw Parser::addError(
                "Invalid integer literal.", token::Span{start, m_currentTokenPos}
            );
        } catch (const std::out_of_range&) {
            throw Parser::addError(
                "Integer literal is out of range.",
                token::Span{start, m_currentTokenPos}
            );
        }

        return ast::addExpression(
            ast::IntegerLiteral{literal, value}, token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::Float)) {
        token::Token literal =
            consumeToken(token::Kind::Float, "Expected float literal.");
        float value;
        try {
            value = std::stof(literal.content);
        } catch (const std::invalid_argument&) {
            throw Parser::addError(
                "Invalid float literal.", token::Span{start, m_currentTokenPos}
            );
        } catch (const std::out_of_range&) {
            throw Parser::addError(
                "Float literal is out of range.", token::Span{start, m_currentTokenPos}
            );
        }

        return ast::addExpression(
            ast::FloatLiteral{literal, value}, token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::String)) {
        token::Token literal =
            consumeToken(token::Kind::String, "Expected string literal.");
        return ast::addExpression(
            ast::StringLiteral{literal, literal.content},
            token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::True)) {
        token::Token literal =
            consumeToken(token::Kind::True, "Expected bool literal.");
        return ast::addExpression(
            ast::BoolLiteral{literal, true}, token::Span{start, m_currentTokenPos}
        );
    }

    if (check(token::Kind::False)) {
        token::Token literal =
            consumeToken(token::Kind::False, "Expected bool literal.");
        return ast::addExpression(
            ast::BoolLiteral{literal, false}, token::Span{start, m_currentTokenPos}
        );
    }

    throw Parser::addError(
        "Expected an expression.",
        token::Span{m_currentTokenPos, m_currentTokenPos + 1},
        {
            .errorIndicatorMessage =
                std::format("Found {0}", token::kindCategory(peekToken().kind)),
            .helpMessage = "Add an expression, or use brackets/braces to declare an "
                           "expression across multiple lines.",
        }
    );
}
