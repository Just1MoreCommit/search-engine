cmake_minimum_required(VERSION 3.16)
project(LocalSearchEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for VS Code / Neovim IntelliSense
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

add_executable(search_engine
    src/main.cpp
    src/parser.cpp
    src/index.cpp
    src/query_engine.cpp
    src/trie.cpp
    src/bk_tree.cpp
)

target_include_directories(search_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party
)

target_link_libraries(search_engine PRIVATE Threads::Threads)

# Platform-specific fixes for cpp-httplib and compiler optimizations
if(WIN32)
    target_compile_definitions(search_engine PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(search_engine PRIVATE ws2_32)
endif()

if(MSVC)
    # /O2 conflicts with /RTC1 (MSVC Debug default), so only apply it outside Debug
    target_compile_options(search_engine PRIVATE /W3 $<$<NOT:$<CONFIG:Debug>>:/O2>)
else()
    target_compile_options(search_engine PRIVATE -Wall -Wextra -O2)
endif()
