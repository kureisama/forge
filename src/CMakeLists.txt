file(GLOB_RECURSE FORGE_CORE_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp")
file(GLOB_RECURSE FORGE_RUNTIME_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/runtime/*.cpp")
file(GLOB_RECURSE FORGE_NET_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/net/*.cpp")
file(GLOB_RECURSE FORGE_AI_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/ai/*.cpp")
file(GLOB_RECURSE FORGE_DATA_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/data/*.cpp")
file(GLOB_RECURSE FORGE_PLUGIN_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/plugin/*.cpp")

add_library(forge STATIC
    ${FORGE_CORE_SRC}
    ${FORGE_RUNTIME_SRC}
    ${FORGE_NET_SRC}
    ${FORGE_AI_SRC}
    ${FORGE_DATA_SRC}
    ${FORGE_PLUGIN_SRC}
)

target_include_directories(forge PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

if(WIN32)
    target_link_libraries(forge PUBLIC ws2_32 mswsock)
elseif(UNIX)
    target_link_libraries(forge PUBLIC pthread)
endif()

add_executable(forge_server "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
target_link_libraries(forge_server PRIVATE forge)