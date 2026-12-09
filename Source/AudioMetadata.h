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
  std::int64_t fileSizeBytes;

  double durationSeconds() const {
    return static_cast<double>(sampleFrames) / sampleRate;
  }

  double averageBitrateKbps() const {
    return static_cast<double>(fileSizeBytes) * 8.0 /
           durationSeconds() / 1000.0;
  }
};
