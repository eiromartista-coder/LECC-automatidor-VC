cmake_minimum_required(VERSION 3.22)
project(LECCAuto VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(LECCAuto
    COMPANY_NAME "LECC" PLUGIN_MANUFACTURER_CODE Lecc PLUGIN_CODE Auto
    FORMATS VST3 PRODUCT_NAME "LECC RMS Automation" VST3_CATEGORIES Fx Analyzer)
juce_generate_juce_header(LECCAuto)
target_sources(LECCAuto PRIVATE Source/Plugin.cpp)
target_compile_definitions(LECCAuto PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(LECCAuto PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
