cmake_minimum_required(VERSION 3.16)
project(MonopolyEasyX LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/source-charset:utf-8>)
endif()

include(CTest)
option(BUILD_EASYX_CLIENT "Build the Windows EasyX game" ${WIN32})
option(BUILD_CLI "Build the text client" ON)

add_library(monopoly_core STATIC
    src/game.cpp src/session.cpp src/turn.cpp
    src/model/card.cpp src/model/dice.cpp src/model/house.cpp
    src/model/map.cpp src/model/player.cpp)
target_include_directories(monopoly_core PUBLIC include)

if(BUILD_CLI)
    add_executable(monopoly_cli src/cli.cpp)
    target_link_libraries(monopoly_cli PRIVATE monopoly_core)
endif()

# Only the desktop client and its UI integration tests need the controller.
if(BUILD_EASYX_CLIENT OR BUILD_TESTING)
    add_library(monopoly_controller STATIC src/controller.cpp)
    target_link_libraries(monopoly_controller PUBLIC monopoly_core)
endif()

if(BUILD_EASYX_CLIENT)
    if(NOT WIN32)
        message(FATAL_ERROR "EasyX requires Windows. Configure with -DBUILD_EASYX_CLIENT=OFF.")
    endif()
    enable_language(RC)
    add_custom_command(
        OUTPUT images.rc
        COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Images.cmake"
        DEPENDS images.zip cmake/Images.cmake
        COMMENT "Packing game images"
        VERBATIM)
    add_executable(monopoly WIN32 src/main.cpp src/app.cpp src/window.cpp images.rc)
    target_compile_definitions(monopoly PRIVATE UNICODE _UNICODE)
    target_link_libraries(monopoly PRIVATE monopoly_controller msimg32)
    set_target_properties(monopoly PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/Release")

    option(FETCH_EASYX "Use a project-local copy of EasyX from easyx.cn" OFF)
    if(FETCH_EASYX)
        include(cmake/EasyX.cmake)
        target_use_easyx(monopoly)
    elseif(MINGW)
        target_link_libraries(monopoly PRIVATE easyxw)
    endif()
    if(MINGW)
        target_link_options(monopoly PRIVATE -static)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(monopoly_tests tests/rules.cpp)
    target_link_libraries(monopoly_tests PRIVATE monopoly_controller)
    add_test(NAME rules COMMAND monopoly_tests)

    add_executable(turn_tests tests/turns.cpp)
    target_link_libraries(turn_tests PRIVATE monopoly_core)
    add_test(NAME turns COMMAND turn_tests)

    add_executable(session_tests tests/session.cpp)
    target_link_libraries(session_tests PRIVATE monopoly_core)
    add_test(NAME session COMMAND session_tests)

    add_executable(state_tests tests/state.cpp)
    target_link_libraries(state_tests PRIVATE monopoly_core)
    add_test(NAME state COMMAND state_tests)
endif()
