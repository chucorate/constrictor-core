#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "compiler/frontend/lexer.hpp"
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
    const LexerError& error,
    std::string_view expectedText,
    std::string_view expectedMessage,
    std::size_t expectedLine,
    std::size_t expectedOffset
) {
    EXPECT_EQ(error.rawText, expectedText);
    EXPECT_EQ(error.message, expectedMessage);
    EXPECT_EQ(error.srcPos.line, expectedLine);
    EXPECT_EQ(error.srcPos.byteOffset, expectedOffset);
}


TEST(LexerTest, EndOfFile) {
    Lexer lexer("");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 1);

    expectToken(tokens[0], TokenKind::EndOfFile, "EOF", 1, 0);
}


TEST(LexerTest, SimpleDeclarationNewline) {
    Lexer lexer("int variable = 42\n");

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
    Lexer lexer("float timer = 0.999;");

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
    Lexer lexer("foo Foo FOO _bar _baR foo123 _123 _ F0O1O2_B3A4R5");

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
    Lexer lexer("   foo\t\tbar");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].rawText, "foo");
    EXPECT_EQ(tokens[1].rawText, "bar");
}


TEST(LexerTest, NewlineTokens) {
    Lexer lexer("\n\n\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Newline);
    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
    EXPECT_EQ(tokens[2].kind, TokenKind::Newline);
}


TEST(LexerTest, MultipleDeclarations) {
    Lexer lexer(
        "int x\n"
        "    float value\n"
        "y"
    );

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
    Lexer lexer(
        "trigger script function on for in while if else return void false true "
        "int float bool str list dict ID GroupID ControlID ItemID TimerID BlockID"
    );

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
    Lexer lexer("integer functions if_else");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[1].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[2].kind, TokenKind::Identifier);
}


TEST(LexerTest, Integers) {
    Lexer lexer("0 1 123456789 -123456789");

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
    Lexer lexer("0.5 1.0 123.456");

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
    Lexer lexer("0123 0000");
  
    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 2);

    EXPECT_EQ(errors[0].message, errors[1].message);
}


TEST(LexerTest, InvalidFloatStartingWithZero) {
    Lexer lexer("01.123");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 1);
    EXPECT_EQ(errors[0].rawText, "01.123");
    //EXPECT_EQ(errors[0].message, "Float ends without digits after the dot.");
    EXPECT_EQ(errors[0].srcPos.line, 1);
    EXPECT_EQ(errors[0].srcPos.byteOffset, 0);

}


TEST(LexerTest, InvalidFloatWithoutEnd) {
    Lexer lexer("12.");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 1);

    EXPECT_EQ(errors[0].rawText, "12.");
    EXPECT_EQ(errors[0].message, "Float ends without digits after the dot.");
    EXPECT_EQ(errors[0].srcPos.line, 1);
    EXPECT_EQ(errors[0].srcPos.byteOffset, 0);
}


TEST(LexerTest, InvalidFloatWithoutStart) {
    Lexer lexer(".99999");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(errors[0], ".99999", "Floats should start with a digit.", 1, 0);
}


TEST(LexerTest, DoubleDots) {
    Lexer lexer("0..5  1.0..2.0  x..y  1..2..3");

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
    Lexer lexer("\"hello world! ñ\"\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].rawText, "\"hello world! ñ\"");
}


TEST(LexerTest, SingleQuotedString) {
    Lexer lexer("'hello world! ñ'\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].rawText, "'hello world! ñ'");
}


TEST(LexerTest, InvalidUnterminatedStrings) {
    Lexer lexer("\"hello world\n");

    EXPECT_FALSE(lexer.tokenize());

    Lexer lexer2("\'hello world\n");

    EXPECT_EQ(lexer2.tokenize(), false);

    Lexer lexer3("\"hello world");

    EXPECT_EQ(lexer3.tokenize(), false);

    Lexer lexer4("\'hello world");

    EXPECT_EQ(lexer4.tokenize(), false);
}


TEST(LexerTest, InvalidNewlineInsideString) {
    Lexer lexer("\"hello\nworld\"");

    EXPECT_FALSE(lexer.tokenize());
}


TEST(LexerTest, Operators) {
    Lexer lexer(
        "+ ++ - -- * ** / % = += -= *= /= %= == ! != < <= <> > >= >< && || : := :: -> . .."
    );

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
            << "Mismatch at token " << i
            << ": got " << tokenKindName(tokens[i].kind);
    }
}


// TODO: Remove once supported
TEST(LexerTest, RejectBitwiseOperators) {
    Lexer lexer("&");

    EXPECT_FALSE(lexer.tokenize());

    Lexer lexer2("|");

    EXPECT_EQ(lexer2.tokenize(), false);
}


TEST(LexerTest, SingleCharacterTokens) {
    Lexer lexer("()[]{},;@\\");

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
    Lexer lexer("// hello world; {} 12.03\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.getTokens();

    ASSERT_EQ(tokens.size(), 3);

    expectToken(tokens[0], TokenKind::SimpleComment, "// hello world; {} 12.03", 1, 0);

    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
}


TEST(LexerTest, CommentsStopsAtNewline) {
    Lexer lexer("// first\nint x\n");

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
    Lexer lexer("ñ");

    EXPECT_FALSE(lexer.tokenize());
}


TEST(LexerTest, ReportMultipleErrors) {
    Lexer lexer(".99 foo 12. bar ¿");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].rawText, ".99");
    EXPECT_EQ(errors[1].rawText, "12.");
    EXPECT_EQ(errors[2].rawText, "¿");
}


TEST(LexerTest, UnknownUTF8CharactersProduceSingleError) {
    Lexer lexer("ñ");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(errors[0],"ñ", "Unknown character found.", 1, 0);
}


TEST(LexerTest, UTF8ByteOffsets) {
    Lexer lexer("ñ € ñ");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].rawText, "ñ");
    EXPECT_EQ(errors[0].srcPos.byteOffset, 0);

    EXPECT_EQ(errors[1].rawText, "€");
    EXPECT_EQ(errors[1].srcPos.byteOffset, 3);

    EXPECT_EQ(errors[2].rawText, "ñ");
    EXPECT_EQ(errors[2].srcPos.byteOffset, 7);
}


TEST(LexerTest, AdjacentUTF8CharactersProduceSeparateErrors) {
    Lexer lexer("ñç¿");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.getErrors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].rawText, "ñ");
    EXPECT_EQ(errors[1].rawText, "ç");
    EXPECT_EQ(errors[2].rawText, "¿");

    EXPECT_EQ(errors[0].srcPos.byteOffset, 0);
    EXPECT_EQ(errors[1].srcPos.byteOffset, 2);
    EXPECT_EQ(errors[2].srcPos.byteOffset, 4);
}
