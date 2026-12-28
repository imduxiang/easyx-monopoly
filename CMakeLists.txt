cmake_minimum_required(VERSION 3.16)
project(MonopolyEasyX LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/source-charset:utf-8)
endif()

add_library(monopoly_core STATIC
    src/game.cpp src/turn.cpp src/controller.cpp
    src/model/card.cpp src/model/dice.cpp src/model/house.cpp
    src/model/map.cpp src/model/player.cpp)
target_include_directories(monopoly_core PUBLIC include)

if(WIN32)
    add_executable(monopoly src/main.cpp src/app.cpp src/window.cpp)
    target_link_libraries(monopoly PRIVATE monopoly_core)
    if(MINGW)
        target_link_libraries(monopoly PRIVATE easyx)
        target_compile_options(monopoly PRIVATE -fexec-charset=GBK)
    endif()
    set_property(TARGET monopoly PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(monopoly_tests tests/rules.cpp)
    target_link_libraries(monopoly_tests PRIVATE monopoly_core)
    add_test(NAME rules COMMAND monopoly_tests)

    add_executable(turn_tests tests/turns.cpp)
    target_link_libraries(turn_tests PRIVATE monopoly_core)
    add_test(NAME turns COMMAND turn_tests)
endif()
