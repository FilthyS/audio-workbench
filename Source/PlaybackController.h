#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <memory>
#include <optional>

class PlaybackController {
public:
  PlaybackController();
  ~PlaybackController();

  std::optional<juce::String> prepareSource(const juce::File &file);
  void activatePreparedSource();
  std::optional<juce::String> play();
  void pause();
  void seek(double seconds);
  double positionSeconds() const;
  bool isPlaying() const;

private:
  juce::AudioFormatManager formatManager;
  juce::AudioDeviceManager deviceManager;
  juce::AudioSourcePlayer sourcePlayer;
  juce::AudioTransportSource transport;
  juce::TimeSliceThread readAheadThread{"Audio read-ahead"};
  std::unique_ptr<juce::AudioFormatReaderSource> currentSource;
  std::unique_ptr<juce::AudioFormatReaderSource> preparedSource;
  bool hasAudioCallback = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackController)
};
