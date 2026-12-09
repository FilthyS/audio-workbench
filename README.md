# AudioWorkbench

AudioWorkbench is a JUCE desktop application for inspecting and playing local WAV and MP3 audio files. It displays audio metadata and a waveform, and lets you zoom, select a time range, seek, play, and pause.

## Requirements

- CMake 3.22 or newer
- A C++17 compiler and standard build tools
- JUCE 9.0.6 source
- Linux development packages for ALSA, FreeType, Fontconfig, and X11

On Debian or Ubuntu, install the system tools and headers with:

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config libasound2-dev \
  libfreetype6-dev libfontconfig1-dev libx11-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxcursor-dev libxcomposite-dev \
  libxrender-dev libxi-dev
```

Clone JUCE 9.0.6. JUCE is a separate dependency and is not included in this repository.

```sh
git clone --branch 9.0.6 --depth 1 \
  https://github.com/juce-framework/JUCE.git "$HOME/JUCE"
```

## Build and run on Linux

Clone this project and enter its directory:

```sh
git clone https://github.com/FilthyS/audio-workbench.git
cd audio-workbench
```

Configure, build, and launch the app:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DJUCE_SOURCE_DIR="$HOME/JUCE"
cmake --build build --parallel 2
./build/audio-workbench_artefacts/Release/AudioWorkbench
```

## Use the application

1. Select **Open file** and choose a WAV or MP3 file.
2. Review the file format, size, duration, average bitrate, sample rate, channels, sample frames, and container bit depth in the file details panel.
3. Inspect the waveform. Drag across it to select a time range, use **+** and **-** to zoom, or click a point to seek.
4. Use **Play** and **Pause**, the seek slider, or the space bar to control playback.

Average bitrate is calculated from the total file size and duration. It represents the effective average bitrate of the file, including container overhead for WAV files.
