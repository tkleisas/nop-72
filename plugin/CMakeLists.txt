juce_add_plugin(NOP72
    COMPANY_NAME "tkleisas"
    COMPANY_WEBSITE "https://github.com/tkleisas/nop-72"
    PRODUCT_NAME "NOP-72"
    VERSION "0.1.0"
    PLUGIN_MANUFACTURER_CODE Tkls
    PLUGIN_CODE Nop7
    BUNDLE_ID "com.tkleisas.nop72"
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument|Synth"
)

target_sources(NOP72 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_compile_definitions(NOP72 PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_include_directories(NOP72 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../core/include
)

target_link_libraries(NOP72 PRIVATE
    nop_core
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

if(NOT MSVC)
    target_compile_options(NOP72 PRIVATE
        -Wno-float-equal
        -Wno-unused-parameter
    )
endif()

juce_add_console_app(Nop72PluginCheck PRODUCT_NAME "NOP-72 Plugin Check")
target_sources(Nop72PluginCheck PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    tests/plugin_check.cpp
)
target_compile_definitions(Nop72PluginCheck PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)
target_include_directories(Nop72PluginCheck PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core/include
)
target_link_libraries(Nop72PluginCheck PRIVATE
    nop_core
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
)
if(NOT MSVC)
    target_compile_options(Nop72PluginCheck PRIVATE
        -Wno-float-equal
        -Wno-unused-parameter
    )
endif()
add_test(NAME nop72_plugin_check COMMAND Nop72PluginCheck)
