cmake_minimum_required(VERSION 3.30)
project(constrictor_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(COMPILER constrictor_compiler)


add_library(${COMPILER}
    compiler/lookup_table.cpp
    compiler/frontend/lexer.cpp
    compiler/frontend/tokens.cpp
    compiler/frontend/parser.cpp
    compiler/frontend/ast.cpp
    compiler/frontend/semantic_analyzer.cpp
)
target_include_directories(${COMPILER} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(constrictor compiler/main.cpp)
target_link_libraries(constrictor PRIVATE ${COMPILER})


include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
)

FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(constrictor_tests
    tests/compiler/test_lexer.cpp
)

target_link_libraries(constrictor_tests PRIVATE gtest_main ${COMPILER})

include(GoogleTest)
gtest_discover_tests(constrictor_tests)
