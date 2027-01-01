cmake_minimum_required(VERSION 3.14)
project(oldname CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../game/src)

add_library(oldname SHARED
    ${ENGINE_DIR}/util.cpp
    ${ENGINE_DIR}/audio.cpp
    ${ENGINE_DIR}/art.cpp
    ${ENGINE_DIR}/on_story.cpp
    ${ENGINE_DIR}/on_codex.cpp
    ${ENGINE_DIR}/on_game.cpp
    ${ENGINE_DIR}/on_render.cpp
    ${ENGINE_DIR}/on_update_android.cpp
    ${ENGINE_DIR}/art_oldname.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/on_font_android.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/android_main.cpp
)

target_include_directories(oldname PRIVATE ${ENGINE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(oldname PRIVATE -O2 -w -finput-charset=UTF-8 -fexec-charset=UTF-8)
target_link_libraries(oldname log android)
