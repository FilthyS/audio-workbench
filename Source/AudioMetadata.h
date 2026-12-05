#pragma once

#include <cstdint>
#include <optional>

enum class AudioFormat { wav, mp3 };

struct AudioMetadata {
  AudioFormat format;
  double sampleRate;
  int channelCount;
  std::optional<int> bitsPerSample;
  std::int64_t sampleFrames;

  double durationSeconds() const {
    return static_cast<double>(sampleFrames) / sampleRate;
  }
};
