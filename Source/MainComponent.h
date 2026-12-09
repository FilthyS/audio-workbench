#pragma once

#include "AudioFileLoader.h"
#include "PlaybackController.h"
#include <JuceHeader.h>
#include <array>
#include <functional>
#include <optional>
#include <utility>

class WaveformView final : public juce::Component,
                           private juce::ChangeListener {
public:
  WaveformView();
  ~WaveformView() override;

  void paint(juce::Graphics &) override;
  void resized() override;
  void setSource(const juce::File &file, double durationSeconds,
                 int channelCount);
  void clearSelection();
  void setPlayhead(double seconds);
  void mouseDown(const juce::MouseEvent &event) override;
  void mouseDrag(const juce::MouseEvent &event) override;
  void mouseUp(const juce::MouseEvent &event) override;

  std::function<void(double)> onSeek;

private:
  juce::Label sectionLabel;
  juce::TextButton selectButton{"Select"};
  juce::TextButton zoomOutButton{"-"};
  juce::TextButton zoomInButton{"+"};
  juce::AudioFormatManager formatManager;
  juce::AudioThumbnailCache thumbnailCache{5};
  juce::AudioThumbnail thumbnail{512, formatManager, thumbnailCache};
  std::optional<double> durationSeconds;
  std::optional<juce::Range<double>> selection;
  std::optional<double> dragStartSeconds;
  double visibleStartSeconds = 0.0;
  double visibleEndSeconds = 0.0;
  double playheadSeconds = 0.0;
  int sourceChannelCount = 0;
  bool sourceAvailable = false;

  void changeListenerCallback(juce::ChangeBroadcaster *) override;
  juce::Rectangle<int> plotBounds() const;
  double timeAtX(int x) const;
  int xAtTime(double seconds) const;
  void zoomBy(double factor);
  void updateSelectionAt(int x);
  void focusWaveform();

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformView)
};

class MetadataPanel final : public juce::Component {
public:
  MetadataPanel();

  void paint(juce::Graphics &) override;
  void resized() override;
  void showMetadata(const AudioDocument &document);

private:
  std::array<juce::Label, 9> fieldLabels;
  std::array<juce::Label, 9> valueLabels;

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
  WaveformView waveformView;
  MetadataPanel metadataPanel;
  TransportControls transportControls;
  juce::TooltipWindow tooltipWindow;
  bool spaceKeyDown = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
