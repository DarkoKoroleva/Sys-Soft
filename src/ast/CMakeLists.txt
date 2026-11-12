find_program(BISON_EXECUTABLE NAMES bison
PATHS
    "/opt/homebrew/opt/bison/bin"  # Для Apple Silicon (M1/M2/M3/M4)
    "/usr/local/opt/bison/bin"     # Для Intel Mac
NO_DEFAULT_PATH
)

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

BISON_TARGET(MyParser
    ${CMAKE_CURRENT_LIST_DIR}/parser.y
    ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.h
)

FLEX_TARGET(MyLexer
    ${CMAKE_CURRENT_LIST_DIR}/lexer.l
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
)

ADD_FLEX_BISON_DEPENDENCY(MyLexer MyParser)

add_library(ast_lib
STATIC
    defs/include/astnode.h
    defs/src/astnode.cpp
    defs/include/astlabels.h
    ${BISON_MyParser_OUTPUTS}
    ${FLEX_MyLexer_OUTPUTS}
)

target_include_directories(ast_lib
PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)
