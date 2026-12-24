cmake_minimum_required(VERSION 3.22)
project(XOVRAudioSuite VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(XOVR_FORMATS VST3 Standalone)

# 1) BACKVERB
juce_add_plugin(XOVRBackVerb
    COMPANY_NAME "XOVR Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Xovr
    PLUGIN_CODE Xvbv
    FORMATS ${XOVR_FORMATS}
    PRODUCT_NAME "BACKVERB")

target_sources(XOVRBackVerb PRIVATE
    Shared/XOVRBufferCapture.h
    Shared/XOVRTheme.h
    Shared/XOVRWaveformView.h
    XOVRBackVerb/PluginProcessor.h
    XOVRBackVerb/PluginProcessor.cpp
    XOVRBackVerb/PluginEditor.h
    XOVRBackVerb/PluginEditor.cpp)

target_compile_definitions(XOVRBackVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(XOVRBackVerb PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# 2) STUTTERVOX
juce_add_plugin(XOVRStutterVox
    COMPANY_NAME "XOVR Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Xovr
    PLUGIN_CODE Xstv
    FORMATS ${XOVR_FORMATS}
    PRODUCT_NAME "STUTTERVOX")

target_sources(XOVRStutterVox PRIVATE
    Shared/XOVRBufferCapture.h
    Shared/XOVRTheme.h
    Shared/XOVRWaveformView.h
    XOVRStutterVox/PluginProcessor.h
    XOVRStutterVox/PluginProcessor.cpp
    XOVRStutterVox/PluginEditor.h
    XOVRStutterVox/PluginEditor.cpp)

target_compile_definitions(XOVRStutterVox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(XOVRStutterVox PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
