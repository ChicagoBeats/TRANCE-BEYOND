cmake_minimum_required(VERSION 3.15)
project(Trance VERSION 0.2.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE-free DSP tests (no JUCE needed):  cmake -B tb -DTRANCE_BUILD_TESTS=ON -DTRANCE_PLUGIN=OFF && cmake --build tb
option(TRANCE_BUILD_TESTS "Build the JUCE-free DSP/engine tests" OFF)
option(TRANCE_PLUGIN "Build the JUCE plugin" ON)

if(TRANCE_BUILD_TESTS)
  foreach(t dsp_tests fx_tests lead_tests quality_audit engine_tests)
    add_executable(${t} tests/${t}.cpp)
  endforeach()
endif()

if(TRANCE_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 6.1.6)
  FetchContent_MakeAvailable(JUCE)
  juce_add_plugin(Trance COMPANY_NAME "S1gns Of L1fe" PLUGIN_MANUFACTURER_CODE S1gn PLUGIN_CODE Trnc
    FORMATS VST3 Standalone IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE PRODUCT_NAME "Trance")
  target_sources(Trance PRIVATE Source/Plugin.cpp Source/PluginEngine.h)
  target_compile_definitions(Trance PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(Trance PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
  # HTML interface: embedded in the plugin and shown with Microsoft Edge WebView2
  set(WV2 "" CACHE PATH "Microsoft.Web.WebView2 NuGet package folder")
  juce_add_binary_data(TranceUI SOURCES ui/ui.html ui/shim.js)
  target_include_directories(Trance PRIVATE ${WV2}/build/native/include)
  target_link_libraries(Trance PRIVATE TranceUI ${WV2}/build/native/x64/WebView2LoaderStatic.lib ole32 oleaut32 shell32 shlwapi user32 advapi32 version)
  juce_generate_juce_header(Trance)
endif()
