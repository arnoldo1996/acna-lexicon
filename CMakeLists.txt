cmake_minimum_required(VERSION 3.22)

project(ACNA_LEXICON VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ACNA AUTOMOD/JUCE/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../ACNA AUTOMOD/JUCE"
                     "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(ACNA_LEXICON
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.lexicon"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcLx
    FORMATS VST3 Standalone
    PRODUCT_NAME "ACNA LEXICON"
    PLUGIN_CATEGORY "Fx"
    VST3_CATEGORIES "Fx"
    DESCRIPTION "Corpus-based concatenative resynthesis instrument"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )

target_sources(ACNA_LEXICON PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/Descriptor.cpp
    Source/DSP/Corpus.cpp
    Source/UI/AcnaKit.cpp
    Source/UI/Theme.cpp
)

file(GLOB ACNA_UI_KIT_SPRITES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/ui-kit/embed/*.png")
juce_add_binary_data(AcnaLexiconKit SOURCES ${ACNA_UI_KIT_SPRITES})

target_include_directories(ACNA_LEXICON PRIVATE Source)
target_compile_definitions(ACNA_LEXICON PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)
target_link_libraries(ACNA_LEXICON
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

target_link_libraries(ACNA_LEXICON PRIVATE AcnaLexiconKit)

juce_generate_juce_header(ACNA_LEXICON)

# Headless smoke test: build a demo corpus, process audio, verify output.
juce_add_console_app(ACNA_LEXICON_SMOKE PRODUCT_NAME "ACNA LEXICON Smoke Test")
target_sources(ACNA_LEXICON_SMOKE PRIVATE
    Tests/SmokeTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/Descriptor.cpp
    Source/DSP/Corpus.cpp
    Source/UI/AcnaKit.cpp
    Source/UI/Theme.cpp
)
target_include_directories(ACNA_LEXICON_SMOKE PRIVATE Source)
target_link_libraries(ACNA_LEXICON_SMOKE PRIVATE
    AcnaLexiconKit
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

