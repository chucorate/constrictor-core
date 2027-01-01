#pragma once
#include <string>

#include "LevelString.hpp"

class Editor {
public:
    Editor(std::string levelString);
    void parseLevelString();
    static Editor createNew();
    const std::string& getLevelString() const;

private:
    StringParser m_stringParser;
};
