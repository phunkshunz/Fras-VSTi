cmake_minimum_required(VERSION 3.22)

project(FRAS VERSION 1.2.1)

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

set(FRAS_FORMATS "VST3;AU;Standalone;${PHZ_EXTRA_FORMATS}" CACHE STRING "JUCE plugin formats")
juce_add_plugin(Fras
    COMPANY_NAME "Phunkshunz Audio"
    PRODUCT_NAME "${FRAS_PRODUCT}"
    BUNDLE_ID "${FRAS_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Phnk
    PLUGIN_CODE ${FRAS_CODE}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Filter
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    LV2URI "${FRAS_LV2}"
    FORMATS ${FRAS_FORMATS})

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

# Panelbild för utveckling: cmake -B build -DFRAS_SNAPSHOT=ON
option(FRAS_SNAPSHOT "Bygg panelbild-verktyget" OFF)
if(FRAS_SNAPSHOT)
    juce_add_console_app(FrasSnapshot PRODUCT_NAME "FrasSnapshot")
    target_include_directories(FrasSnapshot PRIVATE src)
    target_sources(FrasSnapshot PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp tests/gui_snapshot.cpp)
    target_compile_definitions(FrasSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="FRAS" FRAS_TEST_UNLOCKED=1 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
    target_link_libraries(FrasSnapshot PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()

# Ljudmotor-test: cmake -B build -DFRAS_TESTS=ON
option(FRAS_TESTS "Bygg ljudmotor-testet" OFF)
if(FRAS_TESTS)
    juce_add_console_app(FrasEngineTest PRODUCT_NAME "FrasEngineTest")
    target_include_directories(FrasEngineTest PRIVATE src)
    target_sources(FrasEngineTest PRIVATE tests/engine_test.cpp)
    target_compile_definitions(FrasEngineTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_USE_XSHM=0)
    target_link_libraries(FrasEngineTest PRIVATE juce::juce_audio_processors PUBLIC juce::juce_recommended_config_flags)
endif()

# Render the real plugin editor in CI without installing it into a DAW.
add_executable(TelePanelCheck EXCLUDE_FROM_ALL tests/PanelCheck.cpp)
target_include_directories(TelePanelCheck PRIVATE $<TARGET_PROPERTY:Fras,INCLUDE_DIRECTORIES>)
target_compile_definitions(TelePanelCheck PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
target_link_libraries(TelePanelCheck PRIVATE Fras)

include(FetchContent)
FetchContent_Declare(clapjuce GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git GIT_TAG cacbc07d54a86f35c2c4430ab37cdb57b6b746da GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(clapjuce)
clap_juce_extensions_plugin(TARGET Fras CLAP_ID "${FRAS_BUNDLE}" CLAP_FEATURES audio-effect filter)
