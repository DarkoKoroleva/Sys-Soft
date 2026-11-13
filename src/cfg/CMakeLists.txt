add_library(cfg_lib
STATIC
    defs/cfgtypes.h
    lib/include/cfgbuilder.h
    lib/src/cfgbuilder.cpp
    utils/cfgutils.h
)

target_include_directories(cfg_lib
PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(cfg_lib
PUBLIC
    ast_lib
)
