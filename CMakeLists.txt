cmake_minimum_required(VERSION 3.22)
project(fatcat VERSION 0.2.6 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.16-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)
FetchContent_Declare(cat_ui GIT_REPOSITORY https://github.com/SpeakingColors/cat-ui GIT_TAG 1d4a178495bd60867160cf737dfc72992dc78658)
FetchContent_MakeAvailable(cat_ui)

juce_add_binary_data(FatCatFonts SOURCES assets/fonts/BarlowCondensed-SemiBold.ttf assets/fonts/BarlowCondensed-Bold.ttf assets/fonts/JetBrainsMono-Regular.ttf)
set_target_properties(FatCatFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
juce_add_plugin(FatCat
    COMPANY_NAME "Studio 87"
    PLUGIN_MANUFACTURER_CODE Spco
    PLUGIN_CODE Fcat
    FORMATS VST3 Standalone
    PRODUCT_NAME "Fat Cat"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icon/fatcat-512.png" ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icon/fatcat-256.png"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE)
target_sources(FatCat PRIVATE src/common/FxBase.cpp src/common/FxEditor.cpp src/Plugins.cpp src/fatcat/FatCat.cpp)
target_include_directories(FatCat PRIVATE src)
target_compile_definitions(FatCat PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(FatCat PRIVATE FatCatFonts cat_ui juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
