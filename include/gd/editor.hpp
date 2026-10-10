#pragma once
#include <string>

#include "gd/level_string.hpp"


class Editor {
public:
    Editor(std::string levelString);
    void parseLevelString();
    static Editor createNew();
    const std::string& getLevelString() const;

private:
    StringParser m_stringParser;
};
