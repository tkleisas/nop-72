cmake_minimum_required(VERSION 3.22)

project(NOP72 VERSION 0.1.2 LANGUAGES C CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(NOP_BUILD_TESTS "Build headless tests and render tools" ON)
option(NOP_BUILD_VST3 "Build the JUCE VST3 and standalone" OFF)

add_subdirectory(core)

if(NOP_BUILD_TESTS)
    add_subdirectory(tests)

    add_executable(nop_render tools/nop_render/main.cpp)
    target_link_libraries(nop_render PRIVATE nop_core)
endif()

if(NOP_BUILD_VST3)
    set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt)
        add_subdirectory(third_party/JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 7.0.12
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()
    add_subdirectory(plugin)
endif()
