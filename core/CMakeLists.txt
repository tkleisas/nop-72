add_library(nop_core STATIC
    src/engine.cpp
    src/tape.cpp
    src/journal.cpp
    src/sample.cpp
    src/sequencer.cpp
    src/ui/canvas.cpp
    src/ui/screen.cpp)

target_include_directories(nop_core PUBLIC include)
target_include_directories(nop_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party)
target_compile_features(nop_core PUBLIC cxx_std_20)
set_target_properties(nop_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(nop_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
