#include "MainComponent.h"

MainComponent::MainComponent() {
  titleLabel.setText("AudioWorkbench", juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(22.0f, juce::Font::bold));
  statusLabel.setText("Choose a WAV or MP3 file.", juce::dontSendNotification);

  addAndMakeVisible(titleLabel);
  addAndMakeVisible(openButton);
  addAndMakeVisible(statusLabel);

  const std::array<const char *, 7> names{
      "File",          "Format",       "Duration", "Sample rate",
      "Channels",      "Sample frames", "Container bit depth"};

  for (std::size_t i = 0; i < names.size(); ++i) {
    fieldLabels[i].setText(names[i], juce::dontSendNotification);
    fieldLabels[i].setColour(juce::Label::textColourId,
                             getLookAndFeel().findColour(juce::Label::textColourId)
                                 .withAlpha(0.7f));
    valueLabels[i].setText("-", juce::dontSendNotification);
    addAndMakeVisible(fieldLabels[i]);
    addAndMakeVisible(valueLabels[i]);
  }

  openButton.onClick = [this] { chooseFile(); };
  setSize(600, 400);
}

void MainComponent::paint(juce::Graphics &g) {
  g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized() {
  using Px = juce::Grid::Px;
  using Fr = juce::Grid::Fr;

  auto area = getLocalBounds().reduced(24);

  juce::Grid toolbar;
  toolbar.templateColumns = {Fr(1), Px(100)};
  toolbar.templateRows = {Px(36)};
  toolbar.columnGap = Px(16);
  toolbar.items.add(juce::GridItem(titleLabel));
  toolbar.items.add(juce::GridItem(openButton));
  toolbar.performLayout(area.removeFromTop(36));

  area.removeFromTop(8);
  statusLabel.setBounds(area.removeFromTop(24));
  area.removeFromTop(16);

  juce::Grid metadataGrid;
  metadataGrid.templateColumns = {Px(160), Fr(1)};
  metadataGrid.autoRows = Px(26);
  metadataGrid.columnGap = Px(16);
  metadataGrid.rowGap = Px(4);

  for (std::size_t i = 0; i < fieldLabels.size(); ++i) {
    metadataGrid.items.add(juce::GridItem(fieldLabels[i]));
    metadataGrid.items.add(juce::GridItem(valueLabels[i]));
  }

  metadataGrid.performLayout(area);
}

void MainComponent::chooseFile() {
  if (fileChooser != nullptr)
    return;

  fileChooser = std::make_unique<juce::FileChooser>(
      "Open Audio File", juce::File{}, "*.wav;*.mp3");
  openButton.setEnabled(false);
  fileChooser->launchAsync(
      juce::FileBrowserComponent::openMode |
          juce::FileBrowserComponent::canSelectFiles,
      [safeThis = juce::Component::SafePointer<MainComponent>(this)](
          const juce::FileChooser &chooser) {
        if (safeThis == nullptr)
          return;

        const auto file = chooser.getResult();
        safeThis->fileChooser.reset();
        safeThis->openButton.setEnabled(true);
        if (file != juce::File{})
          safeThis->openFile(file);
      });
}

void MainComponent::openFile(const juce::File &file) {
  auto result = loader.load(file);
  if (const auto *error = std::get_if<juce::String>(&result)) {
    statusLabel.setText(*error, juce::dontSendNotification);
    return;
  }

  currentDocument = std::get<AudioDocument>(std::move(result));
  statusLabel.setText({}, juce::dontSendNotification);
  refreshMetadata();
}

void MainComponent::refreshMetadata() {
  jassert(currentDocument.has_value());
  const auto &metadata = currentDocument->metadata();
  const std::array<juce::String, 7> values{
      currentDocument->file().getFileName(),
      metadata.format == AudioFormat::wav ? "WAV" : "MP3",
      juce::String(metadata.durationSeconds(), 3) + " s",
      juce::String(metadata.sampleRate, 0) + " Hz",
      juce::String(metadata.channelCount),
      juce::String(metadata.sampleFrames),
      metadata.format == AudioFormat::mp3
          ? "N/A"
          : (metadata.bitsPerSample.has_value()
                 ? juce::String(*metadata.bitsPerSample) + " bit"
                 : "Unknown")};

  for (std::size_t i = 0; i < values.size(); ++i)
    valueLabels[i].setText(values[i], juce::dontSendNotification);
}
