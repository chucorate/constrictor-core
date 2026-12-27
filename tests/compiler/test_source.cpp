#include <gtest/gtest.h>

#include <stdexcept>

#include "compiler/frontend/source.hpp"


TEST(SourceTest, EmptySource) {
    const Source source{""};

    EXPECT_THROW(source.getLine(1), std::out_of_range);
}


TEST(SourceTest, OneLineSource) {
    const Source source{"ABC"};

    EXPECT_EQ(source.getLine(1), "ABC");

    const Source source2{"DEF\n"};

    EXPECT_EQ(source2.getLine(1), "DEF\n");

    const Source source3{"\n"};

    EXPECT_EQ(source3.getLine(1), "\n");
}


TEST(SourceTest, GetIndividualLines) {
    const Source source{"Ac\nX12\n\n"};

    EXPECT_EQ(source.getLine(1), "Ac\n");
    EXPECT_EQ(source.getLine(2), "X12\n");
    EXPECT_EQ(source.getLine(3), "\n");
}


TEST(SourceTest, LinesOutOfRange) {
    const Source source{"Ac\nX12\n\n"};

    EXPECT_THROW(source.getLine(0), std::out_of_range);
    EXPECT_THROW(source.getLine(4), std::out_of_range);
}


TEST(SourceTest, GetMultipleLines) {
    const Source source{"Ac\nX12\n\n"};

    EXPECT_EQ(source.getLines(1, 2), "Ac\nX12\n");
    EXPECT_EQ(source.getLines(2, 3), "X12\n\n");
    EXPECT_EQ(source.getLines(1, 3), "Ac\nX12\n\n");

    const Source source2{"ABC\nDEF"};

    EXPECT_EQ(source2.getLines(1, 1), "ABC\n");
    EXPECT_EQ(source2.getLines(2, 2), "DEF");
    EXPECT_EQ(source2.getLines(1, 2), "ABC\nDEF");
}


TEST(SourceTest, MultipleLinesOutOfRange) {
    const Source source{"Ac\nX12\n\n"};

    EXPECT_THROW(source.getLines(0, 2), std::out_of_range);
    EXPECT_THROW(source.getLines(2, 4), std::out_of_range);
    EXPECT_THROW(source.getLines(0, 4), std::out_of_range);
}
