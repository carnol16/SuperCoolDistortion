# Super Cool Distortion

A distortion effect plugin for macOS (VST3, AU and Standalone), written in C++17 with [JUCE](https://juce.com). It has eight distortion types, 4x oversampling, a resonant low-pass filter, auto gain, a live transfer curve and an output scope.

The [User Manual](docs/SuperCoolDistortion_UserManual.pdf) explains what every control does.

## Download

A ready-built macOS VST3 (Apple Silicon and Intel) is on the [Releases](../../releases) page. Unzip it and copy `Super Cool Distortion.vst3` into `~/Library/Audio/Plug-Ins/VST3/`. It isn't notarized, so if macOS blocks it, see [If something goes wrong](#if-something-goes-wrong).

To build it yourself, keep reading.

## What you need

| Tool | Why | Link |
|---|---|---|
| A Mac (Apple Silicon or Intel) | Built and run on an Apple Silicon Mac. Intel is built but not run. Windows and Linux are untried | |
| Xcode Command Line Tools | Apple's C++ compiler (the full Xcode app is optional) | Run `xcode-select --install` |
| CMake 3.22 or newer | Configures the build | https://cmake.org/download/ or `brew install cmake` |
| Git | Downloads JUCE | Included with the Command Line Tools |
| JUCE 9.0.5 | The audio plugin framework | https://github.com/juce-framework/JUCE |

JUCE is the **only** external library. STK is not used. The VST3 SDK ships inside JUCE, so there is nothing else to download.

## Build it, step by step

### 1. Install the compiler and CMake

```bash
xcode-select --install
brew install cmake
```

If you don't use Homebrew, install CMake from the link above and make sure `cmake --version` works in Terminal.

### 2. Clone JUCE into your home folder

```bash
git clone --branch 9.0.5 --depth 1 https://github.com/juce-framework/JUCE.git ~/JUCE
```

If you already have JUCE somewhere else, skip this and use `-DJUCE_PATH` in step 4.

### 3. Get this repository

```bash
git clone https://github.com/<your-username>/SuperCoolDistortion.git
cd SuperCoolDistortion
```

Or use **Code > Download ZIP** on GitHub, unzip it, and `cd` into the folder that contains `CMakeLists.txt`.

### 4. Configure

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
```

JUCE somewhere other than `~/JUCE`? Add its path:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=/path/to/JUCE
```

The build makes a universal plugin (Apple Silicon and Intel) by default. To build only for Apple Silicon, which is faster, add `-DCMAKE_OSX_ARCHITECTURES=arm64`.

### 5. Build

```bash
cmake --build build-release -j8
```

The first build takes a few minutes because it compiles JUCE too. Allow about 150 MB of free disk space (250 MB for both Mac types).

### 6. Find the plugin

The finished plugins are in `build-release/NewAudioPlugin_artefacts/Release/`:

| Format | File |
|---|---|
| VST3 | `VST3/Super Cool Distortion.vst3` |
| AU | `AU/Super Cool Distortion.component` |
| Standalone | `Standalone/Super Cool Distortion.app` |

The build also installs the VST3 and AU for you, so DAWs can find them:

- `~/Library/Audio/Plug-Ins/VST3/`
- `~/Library/Audio/Plug-Ins/Components/`

## Run it

**In a DAW:** rescan plugins and add *Super Cool Distortion* to an audio track. Logic and GarageBand use the AU. Reaper, Ableton Live and most others can use the VST3.

**Standalone:**

```bash
open "build-release/NewAudioPlugin_artefacts/Release/Standalone/Super Cool Distortion.app"
```

Choose your input and output in **Options > Audio/MIDI Settings**. Turn your speakers down first: a microphone into a distortion feeds back easily.

## Open it in an editor

**VS Code:** open the project folder and install the *CMake Tools* extension. The build writes `build-release/compile_commands.json`, which gives clangd full code completion.

**Xcode:** needs the full Xcode app. Generate an Xcode project and open it:

```bash
cmake -S . -B build-xcode -G Xcode
open build-xcode/NewAudioPlugin.xcodeproj
```

Choose a scheme such as `NewAudioPlugin_Standalone` and press Run.

## Debug build

Use a separate folder so Debug and Release don't overwrite each other:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
```

## If something goes wrong

| Problem | Fix |
|---|---|
| `JUCE not found at ...` | Clone JUCE to `~/JUCE` (step 2) or pass `-DJUCE_PATH=/path/to/JUCE` |
| `cmake: command not found` | Install CMake (step 1) and open a new Terminal window |
| A downloaded copy of the plugin is blocked by macOS | It isn't notarized. Run `xattr -cr "/path/to/Super Cool Distortion.vst3"`, then rescan |
| The AU doesn't show up | Run `killall -9 AudioComponentRegistrar`, then rescan |
| You want to check the AU | `auval -v aufx Dst1 Cola` |

## Source files

| File | What it does |
|---|---|
| `CMakeLists.txt` | Build configuration |
| `docs/SuperCoolDistortion_UserManual.pdf` | User Manual |
| `Source/distortion.h`, `.cpp` | DSP: waveshapers, oversampling, DC blocker, filter, auto gain, mix |
| `Source/PluginProcessor.h`, `.cpp` | Parameters, audio callback, saving and loading state |
| `Source/PluginEditor.h`, `.cpp` | The plugin window and its layout |
| `Source/RotaryKnob.h` | Knob with a caption and value box |
| `Source/TransferCurve.h` | Live drawing of the distortion curve |
| `Source/MyVisualizer.h` | Output waveform scope |
| `Source/AudioFIFO.h` | Lock-free buffer that carries audio to the scope |
| `Source/DistortionLookAndFeel.h` | Colours and custom drawing |
