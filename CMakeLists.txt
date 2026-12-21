cmake_minimum_required(VERSION 3.22)
cmake_policy(SET CMP0091 NEW)
project(ZTL VERSION 0.1.0)
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_subdirectory(JUCE)
juce_add_plugin(ZTL
    COMPANY_NAME "HEX AUDIO"
    BUNDLE_ID "com.hexaudio.ztl"
    PLUGIN_MANUFACTURER_CODE Hexa
    PLUGIN_CODE Ztl1
    FORMATS VST3 Standalone
    PRODUCT_NAME "ZTL"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument" "Synth")
juce_generate_juce_header(ZTL)
target_sources(ZTL PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ZTL PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ZTL PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
