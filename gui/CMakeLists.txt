cmake_minimum_required(VERSION 3.21)
project(reddysim-gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Svg)

add_executable(reddysim-gui
    src/main.cpp
    src/vcd_parser.h
    src/vcd_parser.cpp
    src/sv_highlighter.h
    src/sv_highlighter.cpp
    src/backend.h
    src/backend.cpp
    src/resources.qrc
)

target_compile_options(reddysim-gui PRIVATE -Wall -Wextra -Wpedantic)

target_link_libraries(reddysim-gui PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
)
