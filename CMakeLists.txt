cmake_minimum_required(VERSION 3.22)
project(Trance VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# static runtime = no VC++ redistributable needed (Windows 7/8 friendly)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(TranceAssets SOURCES Assets/skin_1.jpg Assets/skin_2.jpg Assets/skin_3.jpg Assets/skin_4.jpg Assets/skin_5.jpg Assets/skin_6.jpg)

juce_add_plugin(Trance
    COMPANY_NAME "Hazel Bandz"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Hzbz
    PLUGIN_CODE Trnc
    FORMATS VST3 Standalone
    PRODUCT_NAME "Trance"
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Trance PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.h
    Source/Banks.h
    Source/TrinityBank.h
    Source/UserLibrary.h
    Source/PresetBrowser.h
    Source/Skins.h
    Source/SkinBrowser.h
    Source/Perform.h)

# JUCE_WEB_BROWSER=0 : no WebView2, no browser, ever.
target_compile_definitions(Trance PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(Trance
    PRIVATE TranceAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
