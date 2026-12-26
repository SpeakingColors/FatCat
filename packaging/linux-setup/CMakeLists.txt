# NAME-Setup: the double click installer for Linux. The program is the same for every product: tools/make_linux_setup.py
# appends the product (a zip with setup.json) to it, so nothing here knows about one plugin.
cmake_minimum_required(VERSION 3.22)
project(S87Setup VERSION 1.0.0 LANGUAGES C CXX)
include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.16-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)
# a plain (non PIE) program: file managers then see "application/x-executable" and start it on a double click
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
juce_add_gui_app(S87Setup PRODUCT_NAME "S87Setup" COMPANY_NAME "Studio 87")
target_sources(S87Setup PRIVATE Main.cpp)
target_compile_features(S87Setup PRIVATE cxx_std_17)
target_compile_definitions(S87Setup PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_compile_options(S87Setup PRIVATE -fno-pie)
target_link_options(S87Setup PRIVATE -no-pie -static-libstdc++ -static-libgcc)
target_link_libraries(S87Setup PRIVATE juce::juce_gui_basics juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
