cmake_minimum_required(VERSION 3.30)
project(constrictor_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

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
target_compile_options(${COMPILER} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
add_executable(constrictor compiler/main.cpp)
target_link_libraries(constrictor PRIVATE ${COMPILER})


include(FetchContent)

find_package(GTest CONFIG QUIET)

if (NOT GTest_FOUND)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
    )

    FetchContent_MakeAvailable(googletest)
endif()

enable_testing()

add_executable(constrictor_tests
    tests/compiler/test_lexer.cpp
)

target_link_libraries(constrictor_tests PRIVATE gtest_main ${COMPILER})

if (ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined -static-libasan -static-libubsan)
endif()

include(GoogleTest)
gtest_discover_tests(constrictor_tests)
