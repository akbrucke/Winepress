cmake_minimum_required(VERSION 3.22)
project(Winepress VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.5
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    chowdsp_wdf
    GIT_REPOSITORY https://github.com/Chowdhury-DSP/chowdsp_wdf.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

include(FetchContent)
FetchContent_Declare(
    clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE chowdsp_wdf clap_juce_extensions)

if(WIN32)
    set(WINEPRESS_JUCE_FORMATS VST3)
    set(WINEPRESS_BUILD_CLAP TRUE)
elseif(APPLE)
    set(WINEPRESS_JUCE_FORMATS VST3 AU)
    set(WINEPRESS_BUILD_CLAP FALSE)
else() # Linux
    set(WINEPRESS_JUCE_FORMATS "")
    set(WINEPRESS_BUILD_CLAP TRUE)
endif()

juce_add_plugin(Winepress
    COMPANY_NAME "Hanging Puppet Audio"
    VST3_CATEGORIES Instrument Synth
    BUNDLE_ID "com.hangingpuppetaudio.winepress"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE HpAu
    PLUGIN_CODE Wnpr
    FORMATS ${WINEPRESS_JUCE_FORMATS}
    PRODUCT_NAME "Winepress"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/WinepressIcon.png"
)

juce_add_binary_data(PluginAssets
    SOURCES
        Resources/EBGaramond.ttf
        Resources/Inter.ttf
        Resources/WinepressLogo.svg
)

target_sources(Winepress PRIVATE
    PresetManager.h
    ThemeManager.h
    SynthEngine.h
    Microtuning.h
    PluginProcessor.h
    PluginProcessor.cpp
    PluginEditor.h
    PluginEditor.cpp
)

target_compile_definitions(Winepress PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Winepress PRIVATE
    PluginAssets
    chowdsp::chowdsp_wdf
    juce::juce_audio_utils
    juce::juce_dsp
PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

clap_juce_extensions_plugin(
    TARGET Winepress
    CLAP_ID "com.hangingpuppetaudio.winepress"
    CLAP_FEATURES instrument synthesizer stereo
)