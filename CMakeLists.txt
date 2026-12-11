cmake_minimum_required(VERSION 3.22)

# Build universal binaries (Apple Silicon + Intel). Must come before project().
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures to build")

# 1. Name your plugin project here
project(NewAudioPlugin VERSION 1.0.0 LANGUAGES C CXX)

# Writes build/compile_commands.json so VS Code's clangd can find JUCE headers
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 2. Find the JUCE framework folder
#    Looks in ~/JUCE by default. If yours is somewhere else, configure with:
#    cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=/path/to/JUCE
set(JUCE_PATH "$ENV{HOME}/JUCE" CACHE PATH "Folder where JUCE was cloned")

if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE not found at '${JUCE_PATH}'. Clone it there, or pass -DJUCE_PATH=/path/to/JUCE")
endif()

add_subdirectory("${JUCE_PATH}" build)

# 3. Create the Audio Plugin target
juce_add_plugin(NewAudioPlugin
    COMPANY_NAME "Colton Arnold"
    BUNDLE_ID com.coltonarnold.SuperCoolDistortion   # no spaces allowed
    PLUGIN_MANUFACTURER_CODE Cola           
    PLUGIN_CODE Dst1                        
    IS_SYNTH FALSE                         
    NEEDS_MIDI_INPUT FALSE                  
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE            # Installs into ~/Library/Audio/Plug-Ins
    # Formats you want to build (VST3 and AU are standard for macOS)
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Super Cool Distortion"   # name shown in DAWs
)

# Generates JuceHeader.h so the sources' #include <JuceHeader.h> works
juce_generate_juce_header(NewAudioPlugin)

# 4. Include your C++ source files (Update filenames if different)
target_sources(NewAudioPlugin PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/distortion.cpp
    Source/distortion.h
    # GUI
    Source/AudioFIFO.h
    Source/MyVisualizer.h
    Source/DistortionLookAndFeel.h
    Source/RotaryKnob.h
    Source/TransferCurve.h
)

# 5. Link standard JUCE modules needed for audio processing
target_link_libraries(NewAudioPlugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_plugin_client
    juce::juce_audio_formats
    juce::juce_audio_devices
    juce::juce_audio_basics
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_data_structures
    juce::juce_core
    juce::juce_dsp
)

# No VST2 version of this plugin exists, so don't try to stay compatible with one.
# (Without this, JUCE stops the VST3 build with a parameter-ID #error.)
target_compile_definitions(NewAudioPlugin PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# 6. Use your Apple Clang 17 compiler's modern C++ features
target_compile_features(NewAudioPlugin PUBLIC cxx_std_17)
