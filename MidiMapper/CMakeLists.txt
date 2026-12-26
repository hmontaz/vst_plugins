cmake_minimum_required(VERSION 3.22)
project(MidiMapper VERSION 0.1.1 LANGUAGES C CXX)

set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../vst_dev/JUCE" CACHE PATH "Path to the JUCE source directory")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_PATH}. Set JUCE_PATH to your JUCE source directory.")
endif()
add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_binary_data(MidiMapperAssets SOURCES
    Assets/Learn.svg
    Assets/Clear.svg
    Assets/Latch.svg
    Assets/Monitor.svg
    Assets/Add.svg
    Assets/Delete.svg
    Assets/Up.svg
    Assets/Down.svg)

juce_add_plugin(MidiMapper
    COMPANY_NAME "Hossein Montazeri"
    COMPANY_WEBSITE "https://hmon.ir"
    BUNDLE_ID "com.MidiMapper.MidiMapper"
    PLUGIN_MANUFACTURER_CODE Mdmp
    PLUGIN_CODE Mmap
    FORMATS VST3
    PRODUCT_NAME "MIDI Mapper"
    IS_SYNTH TRUE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(MidiMapper PRIVATE
    Source/ChordNamer.cpp
    Source/ChordNamer.h
    Source/EditorColours.h
    Source/EditorMessages.h
    Source/EditorSizes.h
    Source/MappingState.cpp
    Source/MappingStore.cpp
    Source/MidiMappingEngine.cpp
    Source/MonitorSettings.h
    Source/SoundEngine.cpp
    Source/Sounds/Brass.h
    Source/Sounds/ElectricPiano.h
    Source/Sounds/HollowPad.h
    Source/Sounds/Piano.h
    Source/Sounds/SweepPad.h
    Source/Sounds/ChurchOrgan.h
    Source/Sounds/RockOrgan.h
    Source/Sounds/StringSound.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(MidiMapper PRIVATE cxx_std_17)
target_compile_definitions(MidiMapper PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    MIDI_MAPPER_VERSION_STRING=\"${PROJECT_VERSION}\")
target_link_libraries(MidiMapper PRIVATE
    MidiMapperAssets
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

include(CTest)
if(BUILD_TESTING)
    add_executable(MidiMapperTests
        Tests/TestMain.cpp
        Tests/TestSupport.h
        Tests/MidiTestSupport.h
        Tests/PluginProcessorTests.cpp
        Tests/PluginEditorTests.cpp
        Tests/EditorColoursTests.cpp
        Tests/ChordNamerTests.cpp
        Tests/SoundTests.cpp
        Source/ChordNamer.cpp
        Source/ChordNamer.h
        Source/EditorColours.h
        Source/EditorMessages.h
        Source/EditorSizes.h
        Source/MappingState.cpp
        Source/MappingStore.cpp
        Source/MidiMappingEngine.cpp
        Source/MonitorSettings.h
        Source/SoundEngine.cpp
        Source/Sounds/Brass.h
        Source/Sounds/ElectricPiano.h
        Source/Sounds/HollowPad.h
        Source/Sounds/Piano.h
        Source/Sounds/SweepPad.h
        Source/Sounds/ChurchOrgan.h
        Source/Sounds/RockOrgan.h
        Source/Sounds/StringSound.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_features(MidiMapperTests PRIVATE cxx_std_17)
    target_compile_definitions(MidiMapperTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        MIDI_MAPPER_VERSION_STRING=\"${PROJECT_VERSION}\")
    target_link_libraries(MidiMapperTests PRIVATE MidiMapperAssets juce::juce_audio_utils)
    add_test(NAME PluginProcessorTests COMMAND MidiMapperTests processor)
    add_test(NAME PluginEditorTests COMMAND MidiMapperTests editor)
    add_test(NAME EditorColoursTests COMMAND MidiMapperTests colours)
    add_test(NAME ChordNamerTests COMMAND MidiMapperTests chord)
    add_test(NAME SoundTests COMMAND MidiMapperTests sound)
endif()
