/*
  ==============================================================================

    AudioFileLoader.cpp
    Created: 5 Dec 2026 2:27:07pm
    Author:  filthys

  ==============================================================================
*/

#include "AudioFileLoader.h"
#include "AudioDocument.h"
#include "juce_audio_formats/juce_audio_formats.h"
#include "juce_core/juce_core.h"


AudioFileLoader::AudioFileLoader() { formatManager.registerBasicFormats(); }

AudioFileLoader::~AudioFileLoader() = default;

#if 1
std::variant<AudioDocument, juce::String>
AudioFileLoader::load(const juce::File &file) {
  auto reader = std::unique_ptr<juce::AudioFormatReader>(
      formatManager.createReaderFor(file));

  if (reader == nullptr)
    return juce::String("Could not decode the audio file.");

  AudioMetadata metadata;
  metadata.sampleRate = reader->sampleRate;
  metadata.channelCount = reader->numChannels;
  metadata.sampleFrames = reader->lengthInSamples;
  const auto formatName = reader->getFormatName();
  if (formatName == "MP3 file") {
    metadata.format = AudioFormat::mp3;
  } else if (formatName == "WAV file") {
    metadata.format = AudioFormat::wav;
  } else {
    return juce::String("Unsupported audio format: " + formatName);
  }

  return AudioDocument(metadata, file);
}
#endif
