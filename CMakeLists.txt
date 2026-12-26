cmake_minimum_required(VERSION 3.22)

project(Proximity VERSION 1.0.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Proximity
    COMPANY_NAME "YourName"
    FORMATS VST3 Standalone
    PRODUCT_NAME "Proximity")

target_sources(Proximity PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Proximity PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Proximity
    PRIVATE juce::juce_audio_utils
            juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags)
