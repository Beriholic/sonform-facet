cmake_minimum_required(VERSION 3.22)
project(Facet VERSION 0.5.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

# macOS: default to a deployment target that still supports Intel Macs. Pass
# -DCMAKE_OSX_DEPLOYMENT_TARGET / -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" for a universal build.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

# macOS DAWs (Logic, GarageBand, MainStage) only host Audio Units, so build the AU alongside VST3.
set(FACET_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FACET_FORMATS AU)
endif()

add_library(FacetDSP INTERFACE)
target_include_directories(FacetDSP INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(FacetDSP INTERFACE /utf-8)
endif()

enable_testing()
add_executable(FacetDSPChecks Checks.cpp)
target_link_libraries(FacetDSPChecks PRIVATE FacetDSP)
add_test(NAME facet_dsp COMMAND FacetDSPChecks)

option(FACET_PLUGIN "Build the VST3/AU plug-ins and the standalone instrument" ON)
if(FACET_PLUGIN)
    add_subdirectory("JUCE-9.0.2" juce EXCLUDE_FROM_ALL)
    juce_add_plugin(Facet COMPANY_NAME "WTdusk"
        BUNDLE_ID com.sonform.facet PLUGIN_MANUFACTURER_CODE Hpmd PLUGIN_CODE Tfac
        PRODUCT_NAME "SONFORM Facet" PLUGIN_NAME "SONFORM: Facet" FORMATS ${FACET_FORMATS}
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE COPY_PLUGIN_AFTER_BUILD FALSE
        HARDENED_RUNTIME_ENABLED TRUE)
    target_sources(Facet PRIVATE Plugin.cpp FacetEditor.h FacetL10n.h FretboardState.h FacetMpe.h FacetKeyswitchMap.h
                                  FacetRecorder.h FacetTab.h FacetPdf.h)
    # Keep the existing standalone device and instrument settings file.
    target_compile_definitions(Facet_Standalone PRIVATE JUCE_STANDALONE_SETTINGS_NAME="SONFORM Telecaster FACGCE")
    target_compile_definitions(Facet PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(Facet PRIVATE FacetDSP juce::juce_audio_utils juce::juce_recommended_config_flags)

    juce_add_console_app(FacetEditorChecks PRODUCT_NAME "Facet Editor Checks")
    target_sources(FacetEditorChecks PRIVATE EditorChecks.cpp)
    if(MSVC)
        target_compile_options(FacetEditorChecks PRIVATE /utf-8)
    endif()
    target_link_libraries(FacetEditorChecks PRIVATE Facet juce::juce_audio_utils)
    add_test(NAME facet_editor COMMAND FacetEditorChecks)
endif()
