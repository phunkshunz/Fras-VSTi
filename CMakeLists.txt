cmake_minimum_required(VERSION 3.22)

project(FRAS VERSION 0.4.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: bygg in C++-runtime i pluginet, så att köparen inte behöver installera något extra
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE hämtas automatiskt vid bygget (eller från en lokal mapp med -DFRAS_JUCE_DIR=...)
if(FRAS_JUCE_DIR)
    add_subdirectory(${FRAS_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# Filnamnet är FRAS (utan Ä) så att det funkar överallt. I pluginet heter den FRÄS.
# Linux: bygg även LV2
set(PHZ_EXTRA_FORMATS "")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(PHZ_EXTRA_FORMATS LV2)
endif()
# DEMO: cmake -DFRAS_DEMO=ON ger FRAS-DEMO, ett eget plugin som kan ligga bredvid fullversionen
option(FRAS_DEMO "Bygg demoversionen" OFF)
if(FRAS_DEMO)
    set(FRAS_PRODUCT "FRAS-DEMO")
    set(FRAS_BUNDLE "com.phunkshunz.frasdemo")
    set(FRAS_CODE Fdem)
    set(FRAS_LV2 "https://phunkshunz.github.io/lv2/FrasDemo")
else()
    set(FRAS_PRODUCT "FRAS")
    set(FRAS_BUNDLE "com.phunkshunz.fras")
    set(FRAS_CODE Fras)
    set(FRAS_LV2 "https://phunkshunz.github.io/lv2/Fras")
endif()

juce_add_plugin(Fras
    COMPANY_NAME "phunkshunz"
    PRODUCT_NAME "${FRAS_PRODUCT}"
    BUNDLE_ID "${FRAS_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Phnk
    PLUGIN_CODE ${FRAS_CODE}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Filter
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    LV2URI "${FRAS_LV2}"
    FORMATS VST3 AU Standalone ${PHZ_EXTRA_FORMATS})

target_sources(Fras
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp)

if(FRAS_DEMO)
    target_compile_definitions(Fras PUBLIC FRAS_DEMO=1)
endif()

target_compile_definitions(Fras
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Fras
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# MSVC: läs källkoden som UTF-8, så att å, ä och ö blir rätt
if(MSVC)
    target_compile_options(Fras PRIVATE /utf-8 /bigobj)
endif()
