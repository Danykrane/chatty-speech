cmake_minimum_required(VERSION 3.24 FATAL_ERROR)
project(ChattySpeech VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()

option(CHATTY_BUILD_GUI "Build the Qt application; the command line tool does not need Qt" ON)
include(CTest)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(SndFile REQUIRED)
if (BUILD_TESTING)
    find_package(GTest REQUIRED)
    include(GoogleTest)
endif ()
if (CHATTY_BUILD_GUI)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Core Multimedia Sql Test Widgets)
endif ()

add_subdirectory(extern/sherpa_onnx)
add_subdirectory(application)
if (CHATTY_BUILD_GUI)
    add_subdirectory(gui)
endif ()
