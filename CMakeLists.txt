cmake_minimum_required(VERSION 3.22)
project(Spangulator VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
enable_testing()

# The ladders, the throws and the treatments: plain C++, no JUCE.
add_library(spangle_dsp INTERFACE)
target_include_directories(spangle_dsp INTERFACE dsp)
if(MSVC)
  target_compile_options(spangle_dsp INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/fp:contract>)
endif()
add_executable(dsp_tests tests/dsp_tests.cpp)
target_link_libraries(dsp_tests PRIVATE spangle_dsp)
add_test(NAME dsp COMMAND dsp_tests)

option(SPANGLE_BUILD_PLUGIN "Build the JUCE plugin and its tests" ON)
if(SPANGLE_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)

  # Rendered artwork, made by art/bench.py and art/pack.py.
  file(GLOB SPANGLE_IMAGES CONFIGURE_DEPENDS art/images/*)
  juce_add_binary_data(artwork HEADER_NAME ArtData.h NAMESPACE artdata SOURCES ${SPANGLE_IMAGES})

  # The codes identify the plugin inside saved songs. Never change them.
  juce_add_plugin(Spangulator
    PRODUCT_NAME "The Spangulator"
    COMPANY_NAME "Spangulator Project"
    BUNDLE_ID "local.spangulator.plugin"
    PLUGIN_MANUFACTURER_CODE Hspg
    PLUGIN_CODE Spg1
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Synth
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(Spangulator PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
  target_compile_definitions(Spangulator PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(Spangulator PRIVATE spangle_dsp artwork juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

  juce_add_console_app(plugin_tests PRODUCT_NAME "plugin_tests")
  target_sources(plugin_tests PRIVATE tests/plugin_tests.cpp)
  target_link_libraries(plugin_tests PRIVATE Spangulator spangle_dsp artwork juce::juce_audio_utils)
  add_test(NAME plugin COMMAND plugin_tests)

  # Loads the built VST3 as a host would, and draws on its screen.
  juce_add_console_app(host_test PRODUCT_NAME "host_test")
  target_sources(host_test PRIVATE tests/host_test.cpp)
  target_compile_definitions(host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(host_test PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
  add_dependencies(host_test Spangulator_VST3)
endif()
