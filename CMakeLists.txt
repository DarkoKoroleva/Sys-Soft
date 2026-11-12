cmake_minimum_required(VERSION 3.20)
project(SyntaxAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_PREFIX_PATH "opt/homebrew" "usr/local")
set(BISON_EXECUTABLE "/usr/local/opt/bison/bin/bison")

find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

bison_target(MyParser
    src/parser.y
    ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.h
)

flex_target(MyLexer
    src/lexer.l
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
)

add_flex_bison_dependency(MyLexer MyParser)

add_executable(compiler
    src/main.cpp
    src/defs/astnode.cpp
    src/defs/astnode.h
    src/defs/astlabels.h
    src/controlflowgraph/defs/cfgedge.h
    src/controlflowgraph/defs/cfgbuilder.h
    src/controlflowgraph/defs/cfgbuilder.cpp
    src/controlflowgraph/defs/cfgutils.h
    ${BISON_MyParser_OUTPUTS}
    ${FLEX_MyLexer_OUTPUTS}
)

target_include_directories(compiler
PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)
