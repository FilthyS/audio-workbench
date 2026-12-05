#pragma once

#include "AudioMetadata.h"
#include "juce_core/juce_core.h"

class AudioDocument {
public:
  // AudioDocument();
  AudioDocument(const AudioMetadata &metadata, const juce::File &file) {
    audioMetadata = metadata;
    audioFile = file;
  };
  ~AudioDocument() = default;

  const AudioMetadata &metadata() const { return audioMetadata; }

  const juce::File &file() const { return audioFile; }

private:
  AudioMetadata audioMetadata;
  juce::File audioFile;
};
