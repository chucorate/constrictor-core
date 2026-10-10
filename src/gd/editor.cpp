#include <string>
#include <utility>
#include <fstream>

#include "utils/io.hpp"
#include "gd/editor.hpp"


Editor::Editor(std::string levelString) : 
    m_stringParser(std::move(levelString)) {}; 


Editor Editor::createNew() {
    return Editor(
        io::getTextFile("resources/defaultLevelString")
    );
}


const std::string& Editor::getLevelString() const {
    return m_stringParser.getLevelString();
}


void Editor::parseLevelString() {
    m_stringParser.parse();
}

