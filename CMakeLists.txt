cmake_minimum_required(VERSION 3.22)
project(Gravity VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(DSP_ONLY "Build only the portable DSP tests" OFF)
enable_testing()
add_executable(GravityTests DspTests.cpp)
add_test(NAME Engine COMMAND GravityTests)
if(DSP_ONLY)
    return()
endif()
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    set(juce_archive "${CMAKE_CURRENT_SOURCE_DIR}/JUCE-9.0.7.tar.gz")
    if(NOT EXISTS "${juce_archive}")
        set(juce_archive "https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.7.tar.gz")
    endif()
    FetchContent_Declare(JUCE URL "${juce_archive}"
        URL_HASH SHA256=3c05d36036cd218d4102183e202175a73560b97b083ae3b31a39e02ea012d4d9)
    FetchContent_MakeAvailable(JUCE)
endif()
set(formats VST3)
if(APPLE)
    list(APPEND formats AU)
endif()
juce_add_plugin(Gravity
    COMPANY_NAME "Julas Audio"
    BUNDLE_ID "audio.julas.gravity"
    PLUGIN_MANUFACTURER_CODE Jlas
    PLUGIN_CODE Gvty
    FORMATS ${formats}
    PRODUCT_NAME "Gravity"
    DESCRIPTION "Bass harmonic and subharmonic generator"
    VST3_CATEGORIES Fx Distortion
    AU_SANDBOX_SAFE TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Gravity PRIVATE Plugin.cpp Editor.cpp)
target_compile_definitions(Gravity PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Gravity PRIVATE juce::juce_audio_processors juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)

option(GRAVITY_QA "Build editor and host tests" OFF)
if(GRAVITY_QA)
    add_executable(EditorQA EditorQA.cpp)
    target_include_directories(EditorQA PRIVATE "$<TARGET_PROPERTY:Gravity,INCLUDE_DIRECTORIES>")
    target_link_libraries(EditorQA PRIVATE Gravity)
    juce_add_console_app(HostQA PRODUCT_NAME "Gravity Test Host")
    target_sources(HostQA PRIVATE HostQA.cpp)
    target_compile_definitions(HostQA PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(HostQA PRIVATE juce::juce_audio_processors)
    add_test(NAME Editor COMMAND EditorQA)
    if(APPLE)
        add_executable(AudioUnitQA AudioUnitQA.cpp)
        target_link_libraries(AudioUnitQA PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
        add_test(NAME AudioUnit COMMAND AudioUnitQA "$<TARGET_FILE:Gravity_AU>")
    endif()
    add_test(NAME VST3 COMMAND HostQA "$<GENEX_EVAL:$<TARGET_PROPERTY:Gravity_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
endif()
