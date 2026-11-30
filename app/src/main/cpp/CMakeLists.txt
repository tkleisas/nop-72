cmake_minimum_required(VERSION 3.22.1)
project(nop72 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(oboe REQUIRED CONFIG)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../../../core core)

add_library(nop72 SHARED
    nop_jni.cpp
    AudioOut.cpp)

target_link_libraries(nop72 PRIVATE
    nop_core
    oboe::oboe
    android
    log
    jnigraphics)

target_link_options(nop72 PRIVATE
    "-Wl,-z,max-page-size=16384"
    "-Wl,-z,common-page-size=16384")

target_compile_options(nop72 PRIVATE -Wall -Wextra -Wno-unused-parameter)
