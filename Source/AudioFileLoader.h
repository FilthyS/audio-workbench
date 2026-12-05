#pragma once

#include "AudioDocument.h"
#include "juce_core/juce_core.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <variant>

class AudioFileLoader {
public:
  AudioFileLoader();
  ~AudioFileLoader();

  std::variant<AudioDocument, juce::String> load(const juce::File &file);

private:
  juce::AudioFormatManager formatManager;
};
