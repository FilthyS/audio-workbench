# AudioWorkbench

AudioWorkbench is a JUCE desktop application for inspecting and playing local WAV and MP3 audio files. It displays audio metadata and a waveform, and lets you zoom, select a time range, seek, play, and pause.

## Requirements

- CMake 3.22 or newer, Git, and a C++17 compiler
- Internet access during the first CMake configure so it can fetch JUCE 9.0.6
- On Linux, development packages for ALSA, FreeType, Fontconfig, GTK 3, and X11
- On macOS, Xcode Command Line Tools
- On Windows, Visual Studio 2022 with the C++ desktop development workload

GitHub Actions builds the project on Linux, macOS, and Windows for pushes and pull requests.

## Build on Linux

On Debian or Ubuntu, install the build tools and libraries:

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config libasound2-dev \
  libfreetype6-dev libfontconfig1-dev libgtk-3-dev libx11-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxcursor-dev libxcomposite-dev \
  libxrender-dev libxi-dev
```

Clone the project, configure and build it, then run the application:

```sh
git clone https://github.com/FilthyS/audio-workbench.git
cd audio-workbench
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
./build/audio-workbench_artefacts/Release/AudioWorkbench
```

## Build on macOS

Install Xcode Command Line Tools with `xcode-select --install`, then run:

```sh
git clone https://github.com/FilthyS/audio-workbench.git
cd audio-workbench
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
open build/audio-workbench_artefacts/Release/AudioWorkbench.app
```

## Build on Windows

In a Visual Studio 2022 Developer PowerShell with the C++ desktop development workload installed, run:

```powershell
git clone https://github.com/FilthyS/audio-workbench.git
cd audio-workbench
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release --parallel 2
.\build\audio-workbench_artefacts\Release\AudioWorkbench.exe
```

CMake fetches JUCE 9.0.6 automatically. To build offline with an existing JUCE 9.0.6 checkout, pass its path during configuration with `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE`.

## Use the application

1. Select **Open file** and choose a WAV or MP3 file.
2. Review the file format, size, duration, average bitrate, sample rate, channels, sample frames, and container bit depth in the file details panel.
3. Inspect the waveform. Drag across it to select a time range, use **+** and **-** to zoom, or click a point to seek.
4. Use **Play** and **Pause**, the seek slider, or the space bar to control playback.

Average bitrate is calculated from the total file size and duration. For WAV files, it includes container overhead.
