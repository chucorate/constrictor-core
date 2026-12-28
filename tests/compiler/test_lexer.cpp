#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "compiler/frontend/lexer.hpp"
#include "compiler/frontend/source.hpp"
#include "compiler/frontend/tokens.hpp"


void expectToken(
    const Token& token,
    TokenKind expectedKind,
    std::string_view expectedText,
    std::size_t expectedLine,
    std::size_t expectedOffset
) {
    EXPECT_EQ(token.kind, expectedKind);
    EXPECT_EQ(token.rawText, expectedText);
    EXPECT_EQ(token.srcPos.line, expectedLine);
    EXPECT_EQ(token.srcPos.byteOffset, expectedOffset);
}


void expectError(
    const error::LexerError& error,
    const SourceCode& source,
    std::string_view expectedText,
    std::string_view expectedMessage,
    std::size_t expectedLine,
    std::size_t expectedOffset
) {
    EXPECT_EQ(source.getSubstring(error.span.start, error.span.end), expectedText);
    EXPECT_EQ(error.message, expectedMessage);
    const auto position = source.getPosition(error.span);
    EXPECT_EQ(position.line, expectedLine);
    EXPECT_EQ(position.byteOffset, expectedOffset);
}


TEST(LexerTest, EndOfFile) {
    const SourceCode source{""};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 1);

    expectToken(tokens[0], TokenKind::EndOfFile, "EOF", 1, 0);
}


TEST(LexerTest, SimpleDeclarationNewline) {
    const SourceCode source{"int variable = 42\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 6);

    expectToken(tokens[0], TokenKind::IntType, "int", 1, 0);
    expectToken(tokens[1], TokenKind::Identifier, "variable", 1, 4);
    expectToken(tokens[2], TokenKind::Assign, "=", 1, 13);
    expectToken(tokens[3], TokenKind::Integer, "42", 1, 15);
    expectToken(tokens[4], TokenKind::Newline, "\n", 1, 17);
}


TEST(LexerTest, SimpleDeclarationSemicolon) {
    const SourceCode source{"float timer = 0.999;"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 6);

    expectToken(tokens[0], TokenKind::FloatType, "float", 1, 0);
    expectToken(tokens[1], TokenKind::Identifier, "timer", 1, 6);
    expectToken(tokens[2], TokenKind::Assign, "=", 1, 12);
    expectToken(tokens[3], TokenKind::Float, "0.999", 1, 14);
    expectToken(tokens[4], TokenKind::Semicolon, ";", 1, 19);
}


TEST(LexerTest, Identifiers) {
    const SourceCode source{"foo Foo FOO _bar _baR foo123 _123 _ F0O1O2_B3A4R5"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 10);

    EXPECT_EQ(tokens[0].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[0].rawText, "foo");

    EXPECT_EQ(tokens[1].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[1].rawText, "Foo");

    EXPECT_EQ(tokens[2].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[2].rawText, "FOO");

    EXPECT_EQ(tokens[3].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[3].rawText, "_bar");

    EXPECT_EQ(tokens[4].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[4].rawText, "_baR");

    EXPECT_EQ(tokens[5].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[5].rawText, "foo123");

    EXPECT_EQ(tokens[6].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[6].rawText, "_123");

    EXPECT_EQ(tokens[7].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[7].rawText, "_");

    EXPECT_EQ(tokens[8].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[8].rawText, "F0O1O2_B3A4R5");
}


TEST(LexerTest, IgnoreSpacesAndTabs) {
    const SourceCode source{"   foo\t\tbar"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].rawText, "foo");
    EXPECT_EQ(tokens[1].rawText, "bar");
}


TEST(LexerTest, NewlineTokens) {
    const SourceCode source{"\n\n\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Newline);
    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
    EXPECT_EQ(tokens[2].kind, TokenKind::Newline);
}


TEST(LexerTest, MultipleDeclarations) {
    const SourceCode source{
        "int x\n"
        "    float value\n"
        "y"
    };
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 8);

    expectToken(tokens[0], TokenKind::IntType, "int", 1, 0);
    expectToken(tokens[1], TokenKind::Identifier, "x", 1, 4);
    expectToken(tokens[2], TokenKind::Newline, "\n", 1, 5);

    expectToken(tokens[3], TokenKind::FloatType, "float", 2, 4);
    expectToken(tokens[4], TokenKind::Identifier, "value", 2, 10);
    expectToken(tokens[5], TokenKind::Newline, "\n", 2, 15);

    expectToken(tokens[6], TokenKind::Identifier, "y", 3, 0);
}


TEST(LexerTest, Keywords) {
    const SourceCode source{
        "trigger script function on for in while if else return void false true "
        "int float bool str list dict ID GroupID ControlID ItemID TimerID BlockID"
    };
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    const std::vector<TokenKind> expected = {
        TokenKind::Trigger,
        TokenKind::Script,
        TokenKind::Function,
        TokenKind::On,
        TokenKind::For,
        TokenKind::In,
        TokenKind::While,
        TokenKind::If,
        TokenKind::Else,
        TokenKind::Return,
        TokenKind::Void,
        TokenKind::False,
        TokenKind::True,
        TokenKind::IntType,
        TokenKind::FloatType,
        TokenKind::BoolType,
        TokenKind::StringType,
        TokenKind::ListType,
        TokenKind::DictType,
        TokenKind::IDType,
        TokenKind::GroupIDType,
        TokenKind::ControlIDType,
        TokenKind::ItemIDType,
        TokenKind::TimerIDType,
        TokenKind::BlockIDType,
        TokenKind::EndOfFile,
    };

    ASSERT_EQ(tokens.size(), expected.size());

    for (std::size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(tokens[i].kind, expected[i])
            << "Mismatch at token " << i << std::endl;
    }
}


TEST(LexerTest, KeywordPrefixesRemainIdentifiers) {
    const SourceCode source{"integer functions if_else"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[1].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[2].kind, TokenKind::Identifier);
}


TEST(LexerTest, Integers) {
    const SourceCode source{"0 1 123456789 -123456789"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 6);

    EXPECT_EQ(tokens[0].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[0].rawText, "0");

    EXPECT_EQ(tokens[1].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[1].rawText, "1");

    EXPECT_EQ(tokens[2].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[2].rawText, "123456789");

    EXPECT_EQ(tokens[3].kind, TokenKind::Minus);
    EXPECT_EQ(tokens[3].rawText, "-");

    EXPECT_EQ(tokens[4].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[4].rawText, "123456789");
}


TEST(LexerTest, Floats) {
    const SourceCode source{"0.5 1.0 123.456"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Float);
    EXPECT_EQ(tokens[0].rawText, "0.5");

    EXPECT_EQ(tokens[1].kind, TokenKind::Float);
    EXPECT_EQ(tokens[1].rawText, "1.0");

    EXPECT_EQ(tokens[2].kind, TokenKind::Float);
    EXPECT_EQ(tokens[2].rawText, "123.456");
}


// Assert hex & binary numbers instead, once they are implemented
TEST(LexerTest, InvalidIntegerStartingWithZero) {
    const SourceCode source{"0123 0000"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 2);

    EXPECT_EQ(errors[0].message, errors[1].message);
}


TEST(LexerTest, InvalidFloatStartingWithZero) {
    const SourceCode source{"01.123"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 1);
    expectError(
        errors[0],
        source,
        "01.123",
        "Floats cannot start with multiple digits after a leading zero.",
        1,
        0
    );
}


TEST(LexerTest, InvalidFloatWithoutEnd) {
    const SourceCode source{"12."};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(
        errors[0], source, "12.", "Float ends without digits after the dot.", 1, 0
    );
}


TEST(LexerTest, InvalidFloatWithoutStart) {
    const SourceCode source{".99999"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(errors[0], source, ".99999", "Floats should start with a digit.", 1, 0);
}


TEST(LexerTest, DoubleDots) {
    const SourceCode source{"0..5  1.0..2.0  x..y  1..2..3"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 15);

    EXPECT_EQ(tokens[0].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[0].rawText, "0");
    EXPECT_EQ(tokens[1].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[1].rawText, "..");
    EXPECT_EQ(tokens[2].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[2].rawText, "5");

    EXPECT_EQ(tokens[3].kind, TokenKind::Float);
    EXPECT_EQ(tokens[3].rawText, "1.0");
    EXPECT_EQ(tokens[4].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[4].rawText, "..");
    EXPECT_EQ(tokens[5].kind, TokenKind::Float);
    EXPECT_EQ(tokens[5].rawText, "2.0");

    EXPECT_EQ(tokens[6].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[6].rawText, "x");
    EXPECT_EQ(tokens[7].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[7].rawText, "..");
    EXPECT_EQ(tokens[8].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[8].rawText, "y");

    EXPECT_EQ(tokens[9].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[9].rawText, "1");
    EXPECT_EQ(tokens[10].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[10].rawText, "..");
    EXPECT_EQ(tokens[11].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[11].rawText, "2");
    EXPECT_EQ(tokens[12].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[12].rawText, "..");
    EXPECT_EQ(tokens[13].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[13].rawText, "3");
}


TEST(LexerTest, DoubleQuotedString) {
    const SourceCode source{"\"hello world! ñ\"\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].rawText, "\"hello world! ñ\"");
}


TEST(LexerTest, SingleQuotedString) {
    const SourceCode source{"'hello world! ñ'\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].rawText, "'hello world! ñ'");
}


TEST(LexerTest, InvalidUnterminatedStrings) {
    const SourceCode source{"\"hello world\n"};
    Lexer lexer{source};

    EXPECT_FALSE(lexer.tokenize());

    const SourceCode source2{"\'hello world\n"};
    Lexer lexer2{source2};

    EXPECT_EQ(lexer2.tokenize(), false);

    const SourceCode source3{"\"hello world"};
    Lexer lexer3{source3};

    EXPECT_EQ(lexer3.tokenize(), false);

    const SourceCode source4{"\'hello world"};
    Lexer lexer4{source4};

    EXPECT_EQ(lexer4.tokenize(), false);
}


TEST(LexerTest, InvalidNewlineInsideString) {
    const SourceCode source{"\"hello\nworld\""};
    Lexer lexer{source};

    EXPECT_FALSE(lexer.tokenize());
}


TEST(LexerTest, Operators) {
    const SourceCode source{
        "+ ++ - -- * ** / % = += -= *= /= %= == ! != < <= <> > >= >< && || : := :: -> "
        ". .."
    };
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    const std::vector<TokenKind> expected = {
        TokenKind::Plus,
        TokenKind::OneIncrement,
        TokenKind::Minus,
        TokenKind::OneDecrement,
        TokenKind::Star,
        TokenKind::Power,
        TokenKind::Slash,
        TokenKind::Percent,
        TokenKind::Assign,
        TokenKind::AddAssign,
        TokenKind::SubAssign,
        TokenKind::MulAssign,
        TokenKind::DivAssign,
        TokenKind::ModAssign,
        TokenKind::EQ,
        TokenKind::Not,
        TokenKind::NEQ,
        TokenKind::Less,
        TokenKind::LEQ,
        TokenKind::ExitCollision,
        TokenKind::More,
        TokenKind::GEQ,
        TokenKind::EnterCollision,
        TokenKind::And,
        TokenKind::Or,
        TokenKind::Colon,
        TokenKind::Alias,
        TokenKind::Namespace,
        TokenKind::FuncTypeDecl,
        TokenKind::Dot,
        TokenKind::DoubleDot,
        TokenKind::EndOfFile,
    };

    ASSERT_EQ(tokens.size(), expected.size());

    for (std::size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(tokens[i].kind, expected[i])
            << "Mismatch at token " << i << ": got " << tokenKindName(tokens[i].kind);
    }
}


// TODO: Remove once supported
TEST(LexerTest, RejectBitwiseOperators) {
    const SourceCode source{"&"};
    Lexer lexer{source};

    EXPECT_FALSE(lexer.tokenize());

    const SourceCode source2{"|"};
    Lexer lexer2{source2};

    EXPECT_EQ(lexer2.tokenize(), false);
}


TEST(LexerTest, SingleCharacterTokens) {
    const SourceCode source{"()[]{},;@\\"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    const std::vector<TokenKind> expected = {
        TokenKind::LParen,
        TokenKind::RParen,
        TokenKind::LBracket,
        TokenKind::RBracket,
        TokenKind::LBrace,
        TokenKind::RBrace,
        TokenKind::Comma,
        TokenKind::Semicolon,
        TokenKind::Annotation,
        TokenKind::Backslash,
        TokenKind::EndOfFile
    };

    ASSERT_EQ(tokens.size(), expected.size());

    for (std::size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(tokens[i].kind, expected[i]);
    }
}


TEST(LexerTest, SingleLineComment) {
    const SourceCode source{"// hello world; {} 12.03\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    expectToken(tokens[0], TokenKind::SimpleComment, "// hello world; {} 12.03", 1, 0);

    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
}


TEST(LexerTest, CommentsStopsAtNewline) {
    const SourceCode source{"// first\nint x\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 6);

    EXPECT_EQ(tokens[0].kind, TokenKind::SimpleComment);
    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
    EXPECT_EQ(tokens[2].kind, TokenKind::IntType);
    EXPECT_EQ(tokens[3].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[4].kind, TokenKind::Newline);
}


TEST(LexerTest, UnknownCharacter) {
    const SourceCode source{"ñ"};
    Lexer lexer{source};

    EXPECT_FALSE(lexer.tokenize());
}


TEST(LexerTest, ReportMultipleErrors) {
    const SourceCode source{".99 foo 12. bar ¿"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 3);

    expectError(errors[0], source, ".99", "Floats should start with a digit.", 1, 0);
    expectError(
        errors[1], source, "12.", "Float ends without digits after the dot.", 1, 8
    );
    expectError(errors[2], source, "¿", "Unknown character found.", 1, 16);
}


TEST(LexerTest, UTF8ByteOffsets) {
    const SourceCode source{"ñ € ñ"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 3);

    expectError(errors[0], source, "ñ", "Unknown character found.", 1, 0);
    expectError(errors[1], source, "€", "Unknown character found.", 1, 3);
    expectError(errors[2], source, "ñ", "Unknown character found.", 1, 7);
}


TEST(LexerTest, UnknownUTF8CharactersProduceSingleError) {
    const SourceCode source{"ñ"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(errors[0], source, "ñ", "Unknown character found.", 1, 0);
}


TEST(LexerTest, AdjacentUTF8CharactersProduceSeparateErrors) {
    const SourceCode source{"ñç¿"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 3);

    expectError(errors[0], source, "ñ", "Unknown character found.", 1, 0);
    expectError(errors[1], source, "ç", "Unknown character found.", 1, 2);
    expectError(errors[2], source, "¿", "Unknown character found.", 1, 4);
}
