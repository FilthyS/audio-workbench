#pragma once

#include "AudioFileLoader.h"
#include <JuceHeader.h>
#include <array>
#include <optional>

class WaveformWorkspace final : public juce::Component {
public:
  WaveformWorkspace();

  void paint(juce::Graphics &) override;
  void resized() override;
  void setDuration(double seconds);

private:
  juce::Label sectionLabel;
  juce::TextButton selectButton{"Select"};
  juce::TextButton zoomOutButton{"-"};
  juce::TextButton zoomInButton{"+"};
  std::optional<double> durationSeconds;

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

class MainComponent : public juce::Component {
public:
  MainComponent();
  ~MainComponent() override = default;

  void paint(juce::Graphics &) override;
  void paintOverChildren(juce::Graphics &) override;
  void resized() override;

private:
  void chooseFile();
  void openFile(const juce::File &file);

  AudioFileLoader loader;
  std::optional<AudioDocument> currentDocument;
  std::unique_ptr<juce::FileChooser> fileChooser;
  juce::Label titleLabel;
  juce::Label positionLabel;
  juce::TextButton openButton{"Open file"};
  juce::TextButton playButton{"Play"};
  juce::TextButton pauseButton{"Pause"};
  juce::Slider seekSlider;
  WaveformWorkspace waveformWorkspace;
  MetadataPanel metadataPanel;
  juce::TooltipWindow tooltipWindow;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
