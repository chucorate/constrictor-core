#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "frontend/lexer.hpp"
#include "frontend/tokens.hpp"


void expect_token(
    const Token& token,
    TokenKind expected_kind,
    std::string_view expected_text,
    std::size_t expected_line,
    std::size_t expected_offset
) {
    EXPECT_EQ(token.kind, expected_kind);
    EXPECT_EQ(token.raw_text, expected_text);
    EXPECT_EQ(token.src_pos.line, expected_line);
    EXPECT_EQ(token.src_pos.byte_offset, expected_offset);
}


void expect_error(
    const LexerError& error,
    std::string_view expected_text,
    std::string_view expected_message,
    std::size_t expected_line,
    std::size_t expected_offset
) {
    EXPECT_EQ(error.raw_text, expected_text);
    EXPECT_EQ(error.message, expected_message);
    EXPECT_EQ(error.src_pos.line, expected_line);
    EXPECT_EQ(error.src_pos.byte_offset, expected_offset);
}


TEST(LexerTest, EndOfFile) {
    Lexer lexer("");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 1);

    expect_token(tokens[0], TokenKind::EndOfFile, "EOF", 1, 0);
}


TEST(LexerTest, SimpleDeclarationNewline) {
    Lexer lexer("int variable = 42\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 6);

    expect_token(tokens[0], TokenKind::IntType, "int", 1, 0);
    expect_token(tokens[1], TokenKind::Identifier, "variable", 1, 4);
    expect_token(tokens[2], TokenKind::Assign, "=", 1, 13);
    expect_token(tokens[3], TokenKind::Integer, "42", 1, 15);
    expect_token(tokens[4], TokenKind::Newline, "\n", 1, 17);
}


TEST(LexerTest, SimpleDeclarationSemicolon) {
    Lexer lexer("float timer = 0.999;");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 6);

    expect_token(tokens[0], TokenKind::FloatType, "float", 1, 0);
    expect_token(tokens[1], TokenKind::Identifier, "timer", 1, 6);
    expect_token(tokens[2], TokenKind::Assign, "=", 1, 12);
    expect_token(tokens[3], TokenKind::Float, "0.999", 1, 14);
    expect_token(tokens[4], TokenKind::Semicolon, ";", 1, 19);
}


TEST(LexerTest, Identifiers) {
    Lexer lexer("foo Foo FOO _bar _baR foo123 _123 _ F0O1O2_B3A4R5");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 10);

    EXPECT_EQ(tokens[0].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[0].raw_text, "foo");

    EXPECT_EQ(tokens[1].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[1].raw_text, "Foo");

    EXPECT_EQ(tokens[2].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[2].raw_text, "FOO");

    EXPECT_EQ(tokens[3].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[3].raw_text, "_bar");

    EXPECT_EQ(tokens[4].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[4].raw_text, "_baR");

    EXPECT_EQ(tokens[5].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[5].raw_text, "foo123");

    EXPECT_EQ(tokens[6].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[6].raw_text, "_123");

    EXPECT_EQ(tokens[7].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[7].raw_text, "_");

    EXPECT_EQ(tokens[8].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[8].raw_text, "F0O1O2_B3A4R5");
}


TEST(LexerTest, IgnoreSpacesAndTabs) {
    Lexer lexer("   foo\t\tbar");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].raw_text, "foo");
    EXPECT_EQ(tokens[1].raw_text, "bar");
}


TEST(LexerTest, NewlineTokens) {
    Lexer lexer("\n\n\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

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

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 8);

    expect_token(tokens[0], TokenKind::IntType, "int", 1, 0);
    expect_token(tokens[1], TokenKind::Identifier, "x", 1, 4);
    expect_token(tokens[2], TokenKind::Newline, "\n", 1, 5);

    expect_token(tokens[3], TokenKind::FloatType, "float", 2, 4);
    expect_token(tokens[4], TokenKind::Identifier, "value", 2, 10);
    expect_token(tokens[5], TokenKind::Newline, "\n", 2, 15);

    expect_token(tokens[6], TokenKind::Identifier, "y", 3, 0);
}


TEST(LexerTest, Keywords) {
    Lexer lexer(
        "trigger script function on for in while if else return void false true "
        "int float bool str list dict ID GroupID ControlID ItemID TimerID BlockID"
    );

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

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

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[1].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[2].kind, TokenKind::Identifier);
}


TEST(LexerTest, Integers) {
    Lexer lexer("0 1 123456789 -123456789");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 6);

    EXPECT_EQ(tokens[0].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[0].raw_text, "0");

    EXPECT_EQ(tokens[1].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[1].raw_text, "1");

    EXPECT_EQ(tokens[2].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[2].raw_text, "123456789");

    EXPECT_EQ(tokens[3].kind, TokenKind::Minus);
    EXPECT_EQ(tokens[3].raw_text, "-");

    EXPECT_EQ(tokens[4].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[4].raw_text, "123456789");
}


TEST(LexerTest, Floats) {
    Lexer lexer("0.5 1.0 123.456");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, TokenKind::Float);
    EXPECT_EQ(tokens[0].raw_text, "0.5");

    EXPECT_EQ(tokens[1].kind, TokenKind::Float);
    EXPECT_EQ(tokens[1].raw_text, "1.0");

    EXPECT_EQ(tokens[2].kind, TokenKind::Float);
    EXPECT_EQ(tokens[2].raw_text, "123.456");
}


// Assert hex & binary numbers instead, once they are implemented
TEST(LexerTest, InvalidIntegerStartingWithZero) {
    Lexer lexer("0123 0000");
  
    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 2);

    EXPECT_EQ(errors[0].message, errors[1].message);
}


TEST(LexerTest, InvalidFloatStartingWithZero) {
    Lexer lexer("01.123");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 1);
    EXPECT_EQ(errors[0].raw_text, "01.123");
    //EXPECT_EQ(errors[0].message, "Float ends without digits after the dot.");
    EXPECT_EQ(errors[0].src_pos.line, 1);
    EXPECT_EQ(errors[0].src_pos.byte_offset, 0);

}


TEST(LexerTest, InvalidFloatWithoutEnd) {
    Lexer lexer("12.");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 1);

    EXPECT_EQ(errors[0].raw_text, "12.");
    EXPECT_EQ(errors[0].message, "Float ends without digits after the dot.");
    EXPECT_EQ(errors[0].src_pos.line, 1);
    EXPECT_EQ(errors[0].src_pos.byte_offset, 0);
}


TEST(LexerTest, InvalidFloatWithoutStart) {
    Lexer lexer(".99999");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 1);

    expect_error(errors[0], ".99999", "Floats should start with a digit.", 1, 0);
}


TEST(LexerTest, DoubleDots) {
    Lexer lexer("0..5  1.0..2.0  x..y  1..2..3");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 15);

    EXPECT_EQ(tokens[0].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[0].raw_text, "0");
    EXPECT_EQ(tokens[1].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[1].raw_text, "..");
    EXPECT_EQ(tokens[2].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[2].raw_text, "5");

    EXPECT_EQ(tokens[3].kind, TokenKind::Float);
    EXPECT_EQ(tokens[3].raw_text, "1.0");
    EXPECT_EQ(tokens[4].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[4].raw_text, "..");
    EXPECT_EQ(tokens[5].kind, TokenKind::Float);
    EXPECT_EQ(tokens[5].raw_text, "2.0");

    EXPECT_EQ(tokens[6].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[6].raw_text, "x");
    EXPECT_EQ(tokens[7].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[7].raw_text, "..");
    EXPECT_EQ(tokens[8].kind, TokenKind::Identifier);
    EXPECT_EQ(tokens[8].raw_text, "y");

    EXPECT_EQ(tokens[9].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[9].raw_text, "1");
    EXPECT_EQ(tokens[10].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[10].raw_text, "..");
    EXPECT_EQ(tokens[11].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[11].raw_text, "2");
    EXPECT_EQ(tokens[12].kind, TokenKind::DoubleDot);
    EXPECT_EQ(tokens[12].raw_text, "..");
    EXPECT_EQ(tokens[13].kind, TokenKind::Integer);
    EXPECT_EQ(tokens[13].raw_text, "3");
}


TEST(LexerTest, DoubleQuotedString) {
    Lexer lexer("\"hello world! ñ\"\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].raw_text, "\"hello world! ñ\"");
}


TEST(LexerTest, SingleQuotedString) {
    Lexer lexer("'hello world! ñ'\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, TokenKind::String);
    EXPECT_EQ(tokens[0].raw_text, "'hello world! ñ'");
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

    const auto& tokens = lexer.get_tokens();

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
            << ": got " << token_kind_name(tokens[i].kind);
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

    const auto& tokens = lexer.get_tokens();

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

    const auto& tokens = lexer.get_tokens();

    ASSERT_EQ(tokens.size(), 3);

    expect_token(tokens[0], TokenKind::SimpleComment, "// hello world; {} 12.03", 1, 0);

    EXPECT_EQ(tokens[1].kind, TokenKind::Newline);
}


TEST(LexerTest, CommentsStopsAtNewline) {
    Lexer lexer("// first\nint x\n");

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.get_tokens();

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

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].raw_text, ".99");
    EXPECT_EQ(errors[1].raw_text, "12.");
    EXPECT_EQ(errors[2].raw_text, "¿");
}


TEST(LexerTest, UnknownUTF8CharactersProduceSingleError) {
    Lexer lexer("ñ");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 1);

    expect_error(errors[0],"ñ", "Unknown character found.", 1, 0);
}


TEST(LexerTest, UTF8ByteOffsets) {
    Lexer lexer("ñ € ñ");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].raw_text, "ñ");
    EXPECT_EQ(errors[0].src_pos.byte_offset, 0);

    EXPECT_EQ(errors[1].raw_text, "€");
    EXPECT_EQ(errors[1].src_pos.byte_offset, 3);

    EXPECT_EQ(errors[2].raw_text, "ñ");
    EXPECT_EQ(errors[2].src_pos.byte_offset, 7);
}


TEST(LexerTest, AdjacentUTF8CharactersProduceSeparateErrors) {
    Lexer lexer("ñç¿");

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.get_errors();

    ASSERT_EQ(errors.size(), 3);

    EXPECT_EQ(errors[0].raw_text, "ñ");
    EXPECT_EQ(errors[1].raw_text, "ç");
    EXPECT_EQ(errors[2].raw_text, "¿");

    EXPECT_EQ(errors[0].src_pos.byte_offset, 0);
    EXPECT_EQ(errors[1].src_pos.byte_offset, 2);
    EXPECT_EQ(errors[2].src_pos.byte_offset, 4);
}
