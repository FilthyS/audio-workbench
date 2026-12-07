#include "PlaybackController.h"
#include <cmath>

PlaybackController::PlaybackController() {
  formatManager.registerBasicFormats();
  readAheadThread.startThread();
  sourcePlayer.setSource(&transport);
}

PlaybackController::~PlaybackController() {
  sourcePlayer.setSource(nullptr);
  if (hasAudioCallback)
    deviceManager.removeAudioCallback(&sourcePlayer);
  transport.setSource(nullptr);
  preparedSource.reset();
  currentSource.reset();
  readAheadThread.stopThread(2000);
}

std::optional<juce::String>
PlaybackController::prepareSource(const juce::File &file) {
  preparedSource.reset();

  std::unique_ptr<juce::AudioFormatReader> reader(
      formatManager.createReaderFor(file));
  if (reader == nullptr)
    return "Could not prepare audio playback for this file.";

  if (!std::isfinite(reader->sampleRate) || reader->sampleRate <= 0.0 ||
      reader->lengthInSamples <= 0 ||
      (reader->numChannels != 1 && reader->numChannels != 2))
    return "The audio file has unsupported playback properties.";

  auto source = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
  preparedSource = std::move(source);
  return std::nullopt;
}

void PlaybackController::activatePreparedSource() {
  if (preparedSource == nullptr)
    return;

  pause();
  transport.setSource(nullptr);
  currentSource.reset();
  currentSource = std::move(preparedSource);
  const auto sampleRate = currentSource->getAudioFormatReader()->sampleRate;
  transport.setSource(currentSource.get(), 32768, &readAheadThread, sampleRate, 2);
}

std::optional<juce::String> PlaybackController::play() {
  if (currentSource == nullptr)
    return "No audio file is prepared for playback.";

  auto *device = deviceManager.getCurrentAudioDevice();
  if (hasAudioCallback &&
      (device == nullptr || !device->isOpen() || !device->isPlaying())) {
    deviceManager.removeAudioCallback(&sourcePlayer);
    hasAudioCallback = false;
  }

  if (!hasAudioCallback) {
    const auto error = deviceManager.initialise(0, 2, nullptr, true);
    if (error.isNotEmpty())
      return "Audio output is unavailable: " + error;

    device = deviceManager.getCurrentAudioDevice();
    if (device == nullptr || !device->isOpen())
      return "No audio output device is available.";

    deviceManager.addAudioCallback(&sourcePlayer);
    hasAudioCallback = true;
  }

  if (transport.hasStreamFinished())
    transport.setPosition(0.0);
  transport.start();
  return std::nullopt;
}

void PlaybackController::pause() { transport.stop(); }

void PlaybackController::seek(double seconds) {
  if (currentSource == nullptr || !std::isfinite(seconds))
    return;

  transport.setPosition(juce::jlimit(0.0, transport.getLengthInSeconds(), seconds));
}

double PlaybackController::positionSeconds() const {
  return transport.getCurrentPosition();
}

bool PlaybackController::isPlaying() const {
  auto *device = deviceManager.getCurrentAudioDevice();
  return transport.isPlaying() && hasAudioCallback && device != nullptr &&
         device->isOpen() && device->isPlaying();
}
