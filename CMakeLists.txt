cmake_minimum_required(VERSION 3.22)
project(AudioWorkbench VERSION 1.0.0 LANGUAGES C CXX)

include(FetchContent)

if(DEFINED JUCE_SOURCE_DIR AND NOT DEFINED FETCHCONTENT_SOURCE_DIR_JUCE)
  set(FETCHCONTENT_SOURCE_DIR_JUCE "${JUCE_SOURCE_DIR}" CACHE PATH
      "Use an existing JUCE source checkout")
endif()

FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 9.0.6
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(audio-workbench PRODUCT_NAME "AudioWorkbench")
juce_generate_juce_header(audio-workbench)

target_sources(audio-workbench PRIVATE
  Source/Main.cpp
  Source/MainComponent.cpp
  Source/AudioFileLoader.cpp
  Source/PlaybackController.cpp
)

target_include_directories(audio-workbench PRIVATE Source)
target_compile_features(audio-workbench PRIVATE cxx_std_17)
target_compile_definitions(audio-workbench PRIVATE
  DONT_SET_USING_JUCE_NAMESPACE=1
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_USE_MP3AUDIOFORMAT=1
)
target_link_libraries(audio-workbench PRIVATE
  juce::juce_audio_utils
  juce::juce_audio_formats
  juce::juce_recommended_config_flags
  juce::juce_recommended_warning_flags
)
