#pragma once

#include "AudioFileLoader.h"
#include <JuceHeader.h>
#include <array>
#include <optional>

class MainComponent : public juce::Component {
public:
  MainComponent();
  ~MainComponent() override = default;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  void chooseFile();
  void openFile(const juce::File &file);
  void refreshMetadata();

  AudioFileLoader loader;
  std::optional<AudioDocument> currentDocument;
  std::unique_ptr<juce::FileChooser> fileChooser;
  juce::Label titleLabel;
  juce::TextButton openButton{"Open..."};
  juce::Label statusLabel;
  std::array<juce::Label, 7> fieldLabels;
  std::array<juce::Label, 7> valueLabels;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
