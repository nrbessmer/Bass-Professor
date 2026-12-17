cmake_minimum_required(VERSION 3.22)
project(BassProfessor VERSION 2.7.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" FORCE)

# JUCE_PATH can be set to a pre-cloned local copy. This avoids git
# safe.directory issues when building on external drives, and lets you point at
# whatever JUCE checkout you already use for your other plugins.
if(NOT DEFINED JUCE_PATH)
  set(JUCE_PATH "${CMAKE_SOURCE_DIR}/juce" CACHE PATH "Path to JUCE")
endif()

if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
  message(FATAL_ERROR
    "JUCE not found at ${JUCE_PATH}\n"
    "Clone JUCE (matching your other projects) e.g.:\n"
    "  git clone https://github.com/juce-framework/JUCE.git --branch 8.0.7 ${JUCE_PATH}\n"
    "or configure with -DJUCE_PATH=/path/to/JUCE")
endif()

add_subdirectory("${JUCE_PATH}" juce_build)

juce_add_plugin(BassProfessor
    COMPANY_NAME            "Tully EDM Vibe"
    COMPANY_COPYRIGHT       "(c)(p) 2026 Tully EDM Vibe"
    COMPANY_WEBSITE         "www.tullyedmvibe.com"
    PLUGIN_MANUFACTURER_CODE Tull
    PLUGIN_CODE             Bpro
    FORMATS                 AU VST3 Standalone
    PRODUCT_NAME            "Bass Professor"
    ICON_BIG                 "${CMAKE_CURRENT_SOURCE_DIR}/Resources/TullyIcon.png"
    BUNDLE_ID               com.TullyEDMVibe.BassProfessor
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE     # 2.6: the preset search box needs typed keys
    VST3_CATEGORIES         "Instrument|Synth"
    AU_MAIN_TYPE            kAudioUnitType_MusicDevice
)

target_sources(BassProfessor PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SynthVoice.cpp
    Source/Presets.cpp
)

# Expose Source/ so headers resolve cleanly.
target_include_directories(BassProfessor PRIVATE
    ${CMAKE_SOURCE_DIR}/Source
)

target_compile_definitions(BassProfessor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

# Noisy-but-harmless warnings, matching your Ancient Synth setup.
if(NOT MSVC)   # clang/gcc warning flags (MSVC reads -W as /W and fails)
target_compile_options(BassProfessor PRIVATE
    -Wno-sign-conversion
    -Wno-conversion
    -Wno-shorten-64-to-32
    -Wno-switch-enum
    -Wno-float-equal
    -Wno-shadow
    -Wno-unused-parameter
    -Wno-pedantic
    -Wno-deprecated
)
endif()

target_link_libraries(BassProfessor PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Preset render check + editor screenshots (not part of the plug-in): cmake -DBP_BUILD_TESTS=ON, then build BassProfessorCheck
option(BP_BUILD_TESTS "Build the preset render check / screenshot tool" OFF)
if(BP_BUILD_TESTS)
  add_executable(BassProfessorCheck Tests/PresetCheck.cpp)
  target_include_directories(BassProfessorCheck PRIVATE ${CMAKE_SOURCE_DIR}/Source)
  target_link_libraries(BassProfessorCheck PRIVATE BassProfessor juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
  target_compile_definitions(BassProfessorCheck PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
endif()
