add_executable(nop_tests
    doctest_main.cpp
    alloc_counter.cpp
    test_engine.cpp
    test_tape.cpp
    test_canvas.cpp
    test_screen.cpp
    test_sample.cpp
    test_sequencer.cpp
    test_mixer.cpp
    test_synth.cpp
    test_journal.cpp)

target_link_libraries(nop_tests PRIVATE nop_core)
target_include_directories(nop_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/doctest)
target_compile_definitions(nop_tests PRIVATE DOCTEST_CONFIG_USE_STD_HEADERS)
set_target_properties(nop_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_test(NAME nop_tests COMMAND nop_tests)
