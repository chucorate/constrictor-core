#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "compiler/Source.hpp"
#include "compiler/frontend/Lexer.hpp"
#include "compiler/frontend/Tokens.hpp"


void expectToken(
    const token::Token& token,
    token::Kind expectedKind,
    std::string_view expectedText,
    source::Span expectedSpan
) {
    EXPECT_EQ(token.kind, expectedKind);
    EXPECT_EQ(token.content, expectedText);

    EXPECT_EQ(token.span.start, expectedSpan.start);
    EXPECT_EQ(token.span.end, expectedSpan.end);
}


void expectError(
    const error::CompileError& error,
    const SourceCode& source,
    std::string_view expectedText,
    std::string_view expectedMessage,
    std::size_t expectedLine,
    std::size_t expectedOffset
) {
    const auto& span = error.errorIndicator.span;
    const auto position = source.getPosition(span);

    EXPECT_EQ(source.getSubstring(span.start, span.end), expectedText);
    EXPECT_EQ(error.message, expectedMessage);
    EXPECT_EQ(position.line, expectedLine);
    EXPECT_EQ(position.byteOffset, expectedOffset);
}


TEST(LexerTest, EndOfFile) {
    const SourceCode source{""};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 1);

    expectToken(tokens[0], token::Kind::EndOfFile, "EOF", source::Span{0, 0});
}


TEST(LexerTest, SimpleDeclarationNewline) {
    const SourceCode source{"int variable = 42\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 6);

    expectToken(tokens[0], token::Kind::IntType, "int", source::Span{0, 3});
    expectToken(tokens[1], token::Kind::Identifier, "variable", source::Span{4, 12});
    expectToken(tokens[2], token::Kind::Assign, "=", source::Span{13, 14});
    expectToken(tokens[3], token::Kind::Integer, "42", source::Span{15, 17});
    expectToken(tokens[4], token::Kind::Newline, "\n", source::Span{17, 18});
}


TEST(LexerTest, SimpleDeclarationSemicolon) {
    const SourceCode source{"float timer = 0.999;"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 6);

    expectToken(tokens[0], token::Kind::FloatType, "float", source::Span{0, 5});
    expectToken(tokens[1], token::Kind::Identifier, "timer", source::Span{6, 11});
    expectToken(tokens[2], token::Kind::Assign, "=", source::Span{12, 13});
    expectToken(tokens[3], token::Kind::Float, "0.999", source::Span{14, 19});
    expectToken(tokens[4], token::Kind::Semicolon, ";", source::Span{19, 20});
}


TEST(LexerTest, Identifiers) {
    const SourceCode source{"foo Foo FOO _bar _baR foo123 _123 _ F0O1O2_B3A4R5"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 10);

    EXPECT_EQ(tokens[0].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[0].content, "foo");

    EXPECT_EQ(tokens[1].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[1].content, "Foo");

    EXPECT_EQ(tokens[2].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[2].content, "FOO");

    EXPECT_EQ(tokens[3].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[3].content, "_bar");

    EXPECT_EQ(tokens[4].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[4].content, "_baR");

    EXPECT_EQ(tokens[5].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[5].content, "foo123");

    EXPECT_EQ(tokens[6].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[6].content, "_123");

    EXPECT_EQ(tokens[7].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[7].content, "_");

    EXPECT_EQ(tokens[8].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[8].content, "F0O1O2_B3A4R5");
}


TEST(LexerTest, IgnoreSpacesAndTabs) {
    const SourceCode source{"   foo\t\tbar"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].content, "foo");
    EXPECT_EQ(tokens[1].content, "bar");
}


TEST(LexerTest, NewlineTokens) {
    const SourceCode source{"\n\n\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, token::Kind::Newline);
    EXPECT_EQ(tokens[1].kind, token::Kind::Newline);
    EXPECT_EQ(tokens[2].kind, token::Kind::Newline);
}


TEST(LexerTest, MultipleDeclarations) {
    const SourceCode source{
        "int x\n"
        "    float value\n"
        "y"
    };
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 8);

    expectToken(tokens[0], token::Kind::IntType, "int", source::Span{0, 3});
    expectToken(tokens[1], token::Kind::Identifier, "x", source::Span{4, 5});
    expectToken(tokens[2], token::Kind::Newline, "\n", source::Span{5, 6});

    expectToken(tokens[3], token::Kind::FloatType, "float", source::Span{10, 15});
    expectToken(tokens[4], token::Kind::Identifier, "value", source::Span{16, 21});
    expectToken(tokens[5], token::Kind::Newline, "\n", source::Span{21, 22});

    expectToken(tokens[6], token::Kind::Identifier, "y", source::Span{22, 23});
}


TEST(LexerTest, Keywords) {
    const SourceCode source{
        "trigger script function on for in while if else return void false true "
        "int float bool str list dict ID GroupID ControlID ItemID TimerID BlockID"
    };
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    const std::vector<token::Kind> expected = {
        token::Kind::Trigger,
        token::Kind::Script,
        token::Kind::Function,
        token::Kind::On,
        token::Kind::For,
        token::Kind::In,
        token::Kind::While,
        token::Kind::If,
        token::Kind::Else,
        token::Kind::Return,
        token::Kind::Void,
        token::Kind::False,
        token::Kind::True,
        token::Kind::IntType,
        token::Kind::FloatType,
        token::Kind::BoolType,
        token::Kind::StringType,
        token::Kind::ListType,
        token::Kind::DictType,
        token::Kind::IDType,
        token::Kind::GroupIDType,
        token::Kind::ControlIDType,
        token::Kind::ItemIDType,
        token::Kind::TimerIDType,
        token::Kind::BlockIDType,
        token::Kind::EndOfFile,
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

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[1].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[2].kind, token::Kind::Identifier);
}


TEST(LexerTest, Integers) {
    const SourceCode source{"0 1 123456789 -123456789"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 6);

    EXPECT_EQ(tokens[0].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[0].content, "0");

    EXPECT_EQ(tokens[1].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[1].content, "1");

    EXPECT_EQ(tokens[2].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[2].content, "123456789");

    EXPECT_EQ(tokens[3].kind, token::Kind::Minus);
    EXPECT_EQ(tokens[3].content, "-");

    EXPECT_EQ(tokens[4].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[4].content, "123456789");
}


TEST(LexerTest, Floats) {
    const SourceCode source{"0.5 1.0 123.456"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 4);

    EXPECT_EQ(tokens[0].kind, token::Kind::Float);
    EXPECT_EQ(tokens[0].content, "0.5");

    EXPECT_EQ(tokens[1].kind, token::Kind::Float);
    EXPECT_EQ(tokens[1].content, "1.0");

    EXPECT_EQ(tokens[2].kind, token::Kind::Float);
    EXPECT_EQ(tokens[2].content, "123.456");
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

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 15);

    EXPECT_EQ(tokens[0].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[0].content, "0");
    EXPECT_EQ(tokens[1].kind, token::Kind::DoubleDot);
    EXPECT_EQ(tokens[1].content, "..");
    EXPECT_EQ(tokens[2].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[2].content, "5");

    EXPECT_EQ(tokens[3].kind, token::Kind::Float);
    EXPECT_EQ(tokens[3].content, "1.0");
    EXPECT_EQ(tokens[4].kind, token::Kind::DoubleDot);
    EXPECT_EQ(tokens[4].content, "..");
    EXPECT_EQ(tokens[5].kind, token::Kind::Float);
    EXPECT_EQ(tokens[5].content, "2.0");

    EXPECT_EQ(tokens[6].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[6].content, "x");
    EXPECT_EQ(tokens[7].kind, token::Kind::DoubleDot);
    EXPECT_EQ(tokens[7].content, "..");
    EXPECT_EQ(tokens[8].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[8].content, "y");

    EXPECT_EQ(tokens[9].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[9].content, "1");
    EXPECT_EQ(tokens[10].kind, token::Kind::DoubleDot);
    EXPECT_EQ(tokens[10].content, "..");
    EXPECT_EQ(tokens[11].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[11].content, "2");
    EXPECT_EQ(tokens[12].kind, token::Kind::DoubleDot);
    EXPECT_EQ(tokens[12].content, "..");
    EXPECT_EQ(tokens[13].kind, token::Kind::Integer);
    EXPECT_EQ(tokens[13].content, "3");
}


TEST(LexerTest, DoubleQuotedString) {
    const SourceCode source{"\"hello world! ñ\"\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, token::Kind::String);
    EXPECT_EQ(tokens[0].content, "\"hello world! ñ\"");
}


TEST(LexerTest, SingleQuotedString) {
    const SourceCode source{"'hello world! ñ'\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 3);

    EXPECT_EQ(tokens[0].kind, token::Kind::String);
    EXPECT_EQ(tokens[0].content, "'hello world! ñ'");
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

    const auto& tokens = lexer.tokens();

    const std::vector<token::Kind> expected = {
        token::Kind::Plus,
        token::Kind::OneIncrement,
        token::Kind::Minus,
        token::Kind::OneDecrement,
        token::Kind::Star,
        token::Kind::Power,
        token::Kind::Slash,
        token::Kind::Percent,
        token::Kind::Assign,
        token::Kind::AddAssign,
        token::Kind::SubAssign,
        token::Kind::MulAssign,
        token::Kind::DivAssign,
        token::Kind::ModAssign,
        token::Kind::EQ,
        token::Kind::Not,
        token::Kind::NEQ,
        token::Kind::Less,
        token::Kind::LEQ,
        token::Kind::ExitCollision,
        token::Kind::More,
        token::Kind::GEQ,
        token::Kind::EnterCollision,
        token::Kind::And,
        token::Kind::Or,
        token::Kind::Colon,
        token::Kind::Alias,
        token::Kind::Namespace,
        token::Kind::FuncTypeDecl,
        token::Kind::Dot,
        token::Kind::DoubleDot,
        token::Kind::EndOfFile,
    };

    ASSERT_EQ(tokens.size(), expected.size());

    for (std::size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(tokens[i].kind, expected[i])
            << "Mismatch at token " << i << ": got " << token::kindName(tokens[i].kind);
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

    const auto& tokens = lexer.tokens();

    const std::vector<token::Kind> expected = {
        token::Kind::LParen,
        token::Kind::RParen,
        token::Kind::LBracket,
        token::Kind::RBracket,
        token::Kind::LBrace,
        token::Kind::RBrace,
        token::Kind::Comma,
        token::Kind::Semicolon,
        token::Kind::Annotation,
        token::Kind::Backslash,
        token::Kind::EndOfFile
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

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 3);

    expectToken(
        tokens[0],
        token::Kind::SimpleComment,
        "// hello world; {} 12.03",
        source::Span{0, 24}
    );

    EXPECT_EQ(tokens[1].kind, token::Kind::Newline);
}


TEST(LexerTest, CommentsStopsAtNewline) {
    const SourceCode source{"// first\nint x\n"};
    Lexer lexer{source};

    ASSERT_TRUE(lexer.tokenize());

    const auto& tokens = lexer.tokens();

    ASSERT_EQ(tokens.size(), 6);

    EXPECT_EQ(tokens[0].kind, token::Kind::SimpleComment);
    EXPECT_EQ(tokens[1].kind, token::Kind::Newline);
    EXPECT_EQ(tokens[2].kind, token::Kind::IntType);
    EXPECT_EQ(tokens[3].kind, token::Kind::Identifier);
    EXPECT_EQ(tokens[4].kind, token::Kind::Newline);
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


TEST(LexerTest, UnknownCharactersSingleError) {
    const SourceCode source{"ñ"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 1);

    expectError(errors[0], source, "ñ", "Unknown character found.", 1, 0);
}


TEST(LexerTest, AdjacentUnknownCharactersErrors) {
    const SourceCode source{"ñç¿"};
    Lexer lexer{source};

    ASSERT_FALSE(lexer.tokenize());

    const auto& errors = lexer.errors().getErrors();

    ASSERT_EQ(errors.size(), 3);

    expectError(errors[0], source, "ñ", "Unknown character found.", 1, 0);
    expectError(errors[1], source, "ç", "Unknown character found.", 1, 2);
    expectError(errors[2], source, "¿", "Unknown character found.", 1, 4);
}
