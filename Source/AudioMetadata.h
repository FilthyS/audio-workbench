#pragma once

#include <cstdint>

enum class AudioFormat { wav, mp3 };

struct AudioMetadata {
  AudioFormat format;
  double sampleRate;
  int channelCount;
  int bitsPerSample;
  std::int64_t sampleFrames;

  double durationSeconds() const {
    return static_cast<double>(sampleFrames) / sampleRate;
  }
};
