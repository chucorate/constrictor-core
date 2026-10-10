#include <string>
#include <fstream>

#include "utils/io.hpp"


std::string io::getTextFile(std::string fileLocation) {
    std::ifstream file(fileLocation);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + fileLocation);
    }

    std::string contents{
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    };

    return contents;
}
