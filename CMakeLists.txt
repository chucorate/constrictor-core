cmake_minimum_required(VERSION 3.30)
project(constrictor_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if (ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()


# Compiler


set(COMPILER constrictor)
set(COMPILER_LIB constrictor_compiler)

file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${COMPILER_LIB} ${SOURCES})
target_compile_options(${COMPILER_LIB} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
target_include_directories(${COMPILER_LIB}
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

add_executable(${COMPILER} "${CMAKE_CURRENT_SOURCE_DIR}/cli/main.cpp")
target_include_directories(${COMPILER} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(${COMPILER} PRIVATE ${COMPILER_LIB})


# Tests


set(TESTS constrictor_tests)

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

file(GLOB_RECURSE TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")

add_executable(${TESTS} ${TEST_SOURCES})

target_include_directories(${TESTS} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(${TESTS} PRIVATE gtest_main ${COMPILER_LIB})

include(GoogleTest)

gtest_discover_tests(${TESTS})
