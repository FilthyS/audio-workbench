#pragma once

#include "AudioFileLoader.h"
#include "PlaybackController.h"
#include <JuceHeader.h>
#include <array>
#include <functional>
#include <optional>

class WaveformWorkspace final : public juce::Component {
public:
  WaveformWorkspace();

  void paint(juce::Graphics &) override;
  void resized() override;
  void setDuration(double seconds);
  void setPlayhead(double seconds);
  void mouseUp(const juce::MouseEvent &event) override;

  std::function<void(double)> onSeek;

private:
  juce::Label sectionLabel;
  juce::TextButton selectButton{"Select"};
  juce::TextButton zoomOutButton{"-"};
  juce::TextButton zoomInButton{"+"};
  std::optional<double> durationSeconds;
  double playheadSeconds = 0.0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformWorkspace)
};

class MetadataPanel final : public juce::Component {
public:
  MetadataPanel();

  void paint(juce::Graphics &) override;
  void resized() override;
  void showMetadata(const AudioDocument &document);

private:
  std::array<juce::Label, 7> fieldLabels;
  std::array<juce::Label, 7> valueLabels;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MetadataPanel)
};

class TransportControls final : public juce::Component {
public:
  TransportControls();

  void resized() override;
  void setDuration(double seconds);
  void setPosition(double seconds);
  void setPlaying(bool playing);

  std::function<void()> onPlay;
  std::function<void()> onPause;
  std::function<void(double)> onSeek;

private:
  juce::TextButton playButton{"Play"};
  juce::TextButton pauseButton{"Pause"};
  juce::Slider seekSlider;
  juce::Label positionLabel;
  double durationSeconds = 0.0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportControls)
};

class MainComponent : public juce::Component, private juce::Timer {
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics &) override;
  void paintOverChildren(juce::Graphics &) override;
  void resized() override;
  bool keyPressed(const juce::KeyPress &key) override;
  bool keyStateChanged(bool isKeyDown) override;

private:
  void chooseFile();
  void openFile(const juce::File &file);
  void seekTo(double seconds);
  void startPlayback();
  void pausePlayback();
  void togglePlayback();
  void timerCallback() override;
  void focusOfChildComponentChanged(FocusChangeType cause) override;

  AudioFileLoader loader;
  PlaybackController playbackController;
  std::optional<AudioDocument> currentDocument;
  std::unique_ptr<juce::FileChooser> fileChooser;
  juce::Label titleLabel;
  juce::TextButton openButton{"Open file"};
  WaveformWorkspace waveformWorkspace;
  MetadataPanel metadataPanel;
  TransportControls transportControls;
  juce::TooltipWindow tooltipWindow;
  bool spaceKeyDown = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
