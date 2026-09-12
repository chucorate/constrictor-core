cmake_minimum_required(VERSION 3.30)
project(constrictor_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(constrictor_compiler
    compiler/lexer/lexer.cpp
    compiler/lexer/tokens.cpp
)
target_include_directories(constrictor_compiler PUBLIC include)

add_executable(constrictor compiler/main.cpp)
target_link_libraries(constrictor PRIVATE constrictor_compiler)
