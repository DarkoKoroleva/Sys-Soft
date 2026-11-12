cmake_minimum_required(VERSION 3.16)
project(SyntaxAnalyzer LANGUAGES CXX)

if(POLICY CMP0058)
    cmake_policy(SET CMP0058 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src/ast)
add_subdirectory(src/cfg)

add_executable(compiler src/main.cpp)

target_link_libraries(compiler
PRIVATE
    ast_lib
    cfg_lib
)
