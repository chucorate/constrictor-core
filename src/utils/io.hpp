#pragma once
#include <string>


namespace io {

/// @brief Reads a text file from a path location.
/// @param fileLocation
/// @throws std::runtime_error If the file can't be opened.
/// @return The file's contents as a string.
std::string getTextFile(std::string fileLocation);

}  // namespace io
