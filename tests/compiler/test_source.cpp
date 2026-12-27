#include <gtest/gtest.h>

#include <stdexcept>

#include "compiler/frontend/source.hpp"


TEST(SourceTest, EmptySource) {
    const SourceCode source{""};

    EXPECT_THROW(source.getLine(1), std::out_of_range);
}


TEST(SourceTest, OneLineSource) {
    const SourceCode source{"ABC"};

    EXPECT_EQ(source.getLine(1), "ABC");

    const SourceCode source2{"DEF\n"};

    EXPECT_EQ(source2.getLine(1), "DEF\n");

    const SourceCode source3{"\n"};

    EXPECT_EQ(source3.getLine(1), "\n");
}


TEST(SourceTest, GetIndividualLines) {
    const SourceCode source{"Ac\nX12\n\n"};

    EXPECT_EQ(source.getLine(1), "Ac\n");
    EXPECT_EQ(source.getLine(2), "X12\n");
    EXPECT_EQ(source.getLine(3), "\n");
}


TEST(SourceTest, LinesOutOfRange) {
    const SourceCode source{"Ac\nX12\n\n"};

    EXPECT_THROW(source.getLine(0), std::out_of_range);
    EXPECT_THROW(source.getLine(4), std::out_of_range);
}


TEST(SourceTest, GetMultipleLines) {
    const SourceCode source{"Ac\nX12\n\n"};

    EXPECT_EQ(source.getLines(1, 2), std::vector<std::string>({"Ac\n", "X12\n"}));
    EXPECT_EQ(source.getLines(2, 3), std::vector<std::string>({"X12\n", "\n"}));
    EXPECT_EQ(source.getLines(1, 3), std::vector<std::string>({"Ac\n", "X12\n", "\n"}));

    const SourceCode source2{"ABC\nDEF"};

    EXPECT_EQ(source2.getLines(1, 1), std::vector<std::string>({"ABC\n"}));
    EXPECT_EQ(source2.getLines(2, 2), std::vector<std::string>({"DEF"}));
    EXPECT_EQ(source2.getLines(1, 2), std::vector<std::string>({"ABC\n", "DEF"}));
}


TEST(SourceTest, MultipleLinesOutOfRange) {
    const SourceCode source{"Ac\nX12\n\n"};

    EXPECT_THROW(source.getLines(0, 2), std::out_of_range);
    EXPECT_THROW(source.getLines(2, 4), std::out_of_range);
    EXPECT_THROW(source.getLines(0, 4), std::out_of_range);
}


TEST(SourceTest, GetPositionValid) {
    const SourceCode source{"ABCDE\nFG\nHIJKLM"};
    const source::Span bcd{1, 4};
    const source::Span f{6, 7};
    const source::Span kl{12, 14};
    const source::Span def{3, 7};

    EXPECT_EQ(source.getPosition(bcd), source::Position(1, 1));
    EXPECT_EQ(source.getPosition(f), source::Position(2, 0));
    EXPECT_EQ(source.getPosition(kl), source::Position(3, 3));
    EXPECT_EQ(source.getPosition(def), source::Position(1, 3));
}


TEST(SourceTest, GetPositionBorders) {
    const SourceCode source{"ABC\nDEF"};
    const source::Span abc{0, 3};
    const source::Span def{4, 7};
    const source::Span abc_{0, 4};

    EXPECT_EQ(source.getPosition(abc), source::Position(1, 0));
    EXPECT_EQ(source.getPosition(def), source::Position(2, 0));
    EXPECT_EQ(source.getPosition(abc_), source::Position(1, 0));
}


TEST(SourceTest, GetPositionInvalid) {
    const SourceCode source{"ABCDE\nFG\nHIJKLM"};
    const source::Span opq{16, 19};
    const source::Span ba{2, 1};
    const source::Span az{0, 26};

    EXPECT_THROW(source.getPosition(opq), std::runtime_error);
    EXPECT_THROW(source.getPosition(ba), std::runtime_error);
    EXPECT_THROW(source.getPosition(az), std::runtime_error);
}
