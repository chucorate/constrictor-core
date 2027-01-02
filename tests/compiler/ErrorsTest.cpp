#include <gtest/gtest.h>

#include <sstream>

#include "compiler/Errors.hpp"
#include "compiler/Source.hpp"
#include "utils/Format.hpp"


const std::string capturePrint(error::Handler& handler) {
    std::ostringstream temp;

    auto* cerr = std::cerr.rdbuf(temp.rdbuf());

    handler.print();

    std::cerr.rdbuf(cerr);

    return format::removeColors(temp.str());
}


TEST(ErrorsTest, SingleCharacterSource) {
    const SourceCode source{"a", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{0, 1}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:1:0\n"
        "1 |   a\n"
        "  |   ^\n"
        "\n"
    );
}


TEST(ErrorsTest, StartSingleError) {
    const SourceCode source{"a\n\n\n\na\n\n\n\na", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{0, 1}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:1:0\n"
        "1 |   a\n"
        "  |   ^\n"
        "2 |   \n"
        "3 |   \n"
        "\n"
    );
}


TEST(ErrorsTest, MiddleSingleError) {
    const SourceCode source{"a\n\n\n\na\n\n\n\na", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{5, 6}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:5:0\n"
        "3 |   \n"
        "4 |   \n"
        "5 |   a\n"
        "  |   ^\n"
        "6 |   \n"
        "7 |   \n"
        "\n"
    );
}


TEST(ErrorsTest, EndSingleError) {
    const SourceCode source{"a\n\n\n\na\n\n\n\na", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{10, 11}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:9:0\n"
        "7 |   \n"
        "8 |   \n"
        "9 |   a\n"
        "  |   ^\n"
        "\n"
    );

    const SourceCode source2{"a\n\n\n\na\n\n\n\na\n", "test.cogd"};
    error::Handler handler2{source2};

    handler2.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{10, 11}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler2),
        "LexerError: Test.\n"
        "Source: test.cogd:9:0\n"
        "7 |   \n"
        "8 |   \n"
        "9 |   a\n"
        "  |   ^\n"
        "\n"
    );
}


TEST(ErrorsTest, HelpMessage) {
    const SourceCode source{"a", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{0, 1}, error::LabelKind::Error},
        "This is a help message!",
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:1:0\n"
        "1 |   a\n"
        "  |   ^\n"
        "Help: This is a help message!\n"
        "\n"
    );
}


TEST(ErrorsTest, MultipleErrors) {
    const SourceCode source{"a\nb\nc", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test 1.",
        {source::Span{0, 1}, error::LabelKind::Error},
    });
    handler.append({
        error::ErrorKind::ParseError,
        "Test 2.",
        {source::Span{2, 3}, error::LabelKind::Error},
    });
    handler.append({
        error::ErrorKind::SemanticError,
        "Test 3.",
        {source::Span{4, 5}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test 1.\n"
        "Source: test.cogd:1:0\n"
        "1 |   a\n"
        "  |   ^\n"
        "2 |   b\n"
        "3 |   c\n"
        "\n"
        "ParseError: Test 2.\n"
        "Source: test.cogd:2:0\n"
        "1 |   a\n"
        "2 |   b\n"
        "  |   ^\n"
        "3 |   c\n"
        "\n"
        "SemanticError: Test 3.\n"
        "Source: test.cogd:3:0\n"
        "1 |   a\n"
        "2 |   b\n"
        "3 |   c\n"
        "  |   ^\n"
        "\n"
    );
}


TEST(ErrorsTest, ErrorIndicator) {
    const SourceCode source{"int abc = 1\n", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::ParseError,
        "Test.",
        {source::Span{4, 7}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "ParseError: Test.\n"
        "Source: test.cogd:1:4\n"
        "1 |   int abc = 1\n"
        "  |       ^^^\n"
        "\n"
    );
}


TEST(ErrorsTest, LineNumberPadding) {
    const SourceCode source{"a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\n", "test.cogd"};
    error::Handler handler{source};

    handler.append({
        error::ErrorKind::LexerError,
        "Test.",
        {source::Span{16, 17}, error::LabelKind::Error},
    });

    EXPECT_EQ(
        capturePrint(handler),
        "LexerError: Test.\n"
        "Source: test.cogd:9:0\n"
        "7  |   g\n"
        "8  |   h\n"
        "9  |   i\n"
        "   |   ^\n"
        "10 |   j\n"
        "11 |   k\n"
        "\n"
    );
}


// TODO: Test error spans that cross multiple lines
