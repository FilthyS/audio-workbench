#include "MainComponent.h"
#include <cmath>
#include <limits>
#include <vector>

namespace {
const auto paper = juce::Colour(0xfffdfdfd);
const auto ink = juce::Colour(0xff111111);
const auto mutedInk = juce::Colour(0xff666666);
const auto rule = juce::Colour(0xffd5d5d5);
const auto gridLine = juce::Colour(0xffececec);
const auto signalRed = juce::Colour(0xffe4002b);

juce::Font uiFont(float size, const juce::String &style);

class SquareButtonLookAndFeel final : public juce::LookAndFeel_V4 {
public:
  void drawButtonBackground(juce::Graphics &g, juce::Button &button,
                            const juce::Colour &backgroundColour,
                            bool highlighted, bool down) override {
    auto fill = backgroundColour;
    const auto isDarkAction = backgroundColour == ink;
    if (!button.isEnabled())
      fill = juce::Colour(0xfff0f0f0);
    else if (isDarkAction && down)
      fill = juce::Colour(0xff252525);
    else if (isDarkAction && highlighted)
      fill = juce::Colour(0xff383838);
    else if (down)
      fill = fill.darker(0.3f);
    else if (highlighted)
      fill = fill.darker(0.18f);

    g.setColour(fill);
    g.fillRect(button.getLocalBounds());
    if (button.isEnabled() && highlighted) {
      g.setColour(isDarkAction
                      ? (down ? juce::Colour(0xff858585)
                              : juce::Colour(0xff555555))
                      : ink);
      g.drawRect(button.getLocalBounds().reduced(1), 1);
    }
  }

  juce::Font getTextButtonFont(juce::TextButton &, int) override {
    return uiFont(16.0f, "Regular");
  }

  void drawButtonText(juce::Graphics &g, juce::TextButton &button,
                      bool, bool) override {
    const auto colourId = button.getToggleState()
                              ? juce::TextButton::textColourOnId
                              : juce::TextButton::textColourOffId;
    g.setColour(button.isEnabled() ? button.findColour(colourId) : mutedInk);
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds().reduced(8, 0),
                     juce::Justification::centred, 1);
  }
};

SquareButtonLookAndFeel &squareButtonLookAndFeel() {
  static SquareButtonLookAndFeel lookAndFeel;
  return lookAndFeel;
}

const std::vector<juce::String> &preferredFallbacks() {
  static const auto fallbacks = [] {
    const auto language = juce::SystemStats::getUserLanguage().toLowerCase();
    const auto region = juce::SystemStats::getUserRegion().toUpperCase();
    juce::String preferredCjk;

    if (language == "ja" || region == "JP")
      preferredCjk = "Noto Sans CJK JP";
    else if (language == "ko" || region == "KR")
      preferredCjk = "Noto Sans CJK KR";
    else if (language == "zh" && (region == "CN" || region == "SG"))
      preferredCjk = "Noto Sans CJK SC";
    else if (language == "zh" && region == "TW")
      preferredCjk = "Noto Sans CJK TC";
    else if (language == "zh" && (region == "HK" || region == "MO"))
      preferredCjk = "Noto Sans CJK HK";

    std::vector<juce::String> families;
    if (preferredCjk.isEmpty()) {
      families.emplace_back("Liberation Sans");
      return families;
    }

    families.push_back(preferredCjk);

    for (const auto *family : {"Noto Sans CJK SC", "Noto Sans CJK TC",
                               "Noto Sans CJK HK", "Noto Sans CJK JP",
                               "Noto Sans CJK KR"}) {
      if (juce::String(family) != preferredCjk)
        families.emplace_back(family);
    }

    families.push_back(juce::Font::getDefaultSansSerifFontName());
    families.emplace_back("Liberation Sans");
    return families;
  }();
  return fallbacks;
}

juce::Font uiFont(float size, const juce::String &style = "Regular") {
  return juce::Font(juce::FontOptions(size)
                        .withName("Nimbus Sans")
                        .withStyle(style)
                        .withFallbacks(preferredFallbacks()));
}

juce::String formatTime(double seconds) {
  const auto roundedTenths = std::round(seconds * 10.0);
  if (!std::isfinite(roundedTenths) ||
      roundedTenths >= static_cast<double>(std::numeric_limits<std::int64_t>::max()))
    return "--:--.-";

  const auto tenths = static_cast<std::int64_t>(roundedTenths);
  const auto wholeSeconds = tenths / 10;
  const auto fraction = tenths % 10;
  const auto minutes = wholeSeconds / 60;
  const auto remainder = wholeSeconds % 60;
  return juce::String(minutes).paddedLeft('0', 2) + ":" +
         juce::String(remainder).paddedLeft('0', 2) + "." +
         juce::String(fraction);
}
}

WaveformWorkspace::WaveformWorkspace() {
  sectionLabel.setText("WAVEFORM", juce::dontSendNotification);
  sectionLabel.setFont(uiFont(16.0f, "Bold"));
  sectionLabel.setColour(juce::Label::textColourId, ink);
  sectionLabel.setBorderSize(juce::BorderSize<int>(0));
  addAndMakeVisible(sectionLabel);
  addAndMakeVisible(selectButton);
  addAndMakeVisible(zoomOutButton);
  addAndMakeVisible(zoomInButton);
  for (auto *button : {&selectButton, &zoomOutButton, &zoomInButton}) {
    button->setLookAndFeel(&squareButtonLookAndFeel());
    button->setColour(juce::TextButton::buttonColourId, paper);
    button->setColour(juce::TextButton::textColourOffId, mutedInk);
  }
  selectButton.setEnabled(false);
  zoomOutButton.setEnabled(false);
  zoomInButton.setEnabled(false);
}

void WaveformWorkspace::setDuration(double seconds) {
  durationSeconds = seconds;
  playheadSeconds = 0.0;
  repaint();
}

void WaveformWorkspace::setPlayhead(double seconds) {
  playheadSeconds = durationSeconds.has_value()
                        ? juce::jlimit(0.0, *durationSeconds, seconds)
                        : 0.0;
  repaint();
}

void WaveformWorkspace::mouseUp(const juce::MouseEvent &event) {
  if (!durationSeconds.has_value() || event.mouseWasDraggedSinceMouseDown())
    return;

  const auto chart = juce::Rectangle<int>(0, 64, getWidth(), getHeight() - 116);
  if (!chart.contains(event.getPosition()))
    return;

  const auto lastPixel = juce::jmax(1, getWidth() - 1);
  const auto proportion = juce::jlimit(
      0.0, 1.0, static_cast<double>(event.x) / lastPixel);
  if (onSeek)
    onSeek(proportion * *durationSeconds);
}

void WaveformWorkspace::paint(juce::Graphics &g) {
  g.setColour(rule);
  g.drawHorizontalLine(40, 0.0f, static_cast<float>(getWidth()));

  const auto chartTop = 64;
  const auto chartBottom = getHeight() - 32;
  const auto chartHeight = chartBottom - chartTop;
  if (chartHeight <= 0)
    return;

  const auto labelHeight = 20;
  const auto axisY = chartBottom - labelHeight;
  const auto top = static_cast<float>(chartTop);
  const auto bottom = static_cast<float>(axisY);
  const auto width = static_cast<float>(juce::jmax(0, getWidth() - 1));

  g.setColour(gridLine);
  for (int i = 0; i <= 4; ++i) {
    const auto x = width * static_cast<float>(i) / 4.0f;
    g.drawVerticalLine(static_cast<int>(x), top, bottom);
  }
  g.drawHorizontalLine(static_cast<int>((top + bottom) * 0.5f), 0.0f, width);

  g.setColour(ink);
  g.drawHorizontalLine(static_cast<int>(bottom), 0.0f, width);
  for (int i = 0; i <= 4; ++i) {
    const auto x = width * static_cast<float>(i) / 4.0f;
    g.drawVerticalLine(static_cast<int>(x), bottom - 5.0f, bottom + 1.0f);
  }

  if (durationSeconds.has_value()) {
    const auto playheadX = width * static_cast<float>(
        juce::jlimit(0.0, *durationSeconds,
                     playheadSeconds) / *durationSeconds);
    g.setColour(signalRed);
    g.drawLine(playheadX, top, playheadX, bottom, 2.0f);
    g.fillEllipse(playheadX - 4.0f, top - 4.0f, 8.0f, 8.0f);
  }

  if (!durationSeconds.has_value()) {
    g.setColour(mutedInk);
    g.setFont(uiFont(16.0f));
    g.drawText("Open a file to set the timeline", 0, chartTop,
               getWidth(), axisY - chartTop,
               juce::Justification::centred);
    return;
  }

  g.setFont(uiFont(16.0f));
  g.setColour(mutedInk);
  const auto half = *durationSeconds * 0.5;
  g.drawText(formatTime(0.0), 0, axisY + 4, 84, labelHeight - 4,
             juce::Justification::centredLeft);
  g.drawText(formatTime(half), getWidth() / 2 - 42, axisY + 4, 84,
             labelHeight - 4, juce::Justification::centred);
  g.drawText(formatTime(*durationSeconds), getWidth() - 84, axisY + 4, 84,
             labelHeight - 4, juce::Justification::centredRight);

  g.setColour(mutedInk.withAlpha(0.75f));
  g.drawText("Waveform preview unavailable", 0, chartTop,
             getWidth(), chartHeight - labelHeight,
             juce::Justification::centred);
}

void WaveformWorkspace::resized() {
  using Px = juce::Grid::Px;
  using Fr = juce::Grid::Fr;

  juce::Grid toolbar;
  toolbar.templateColumns = {Fr(1), Px(76), Px(40), Px(40)};
  toolbar.templateRows = {Px(32)};
  toolbar.columnGap = Px(8);
  toolbar.items.add(juce::GridItem(sectionLabel));
  toolbar.items.add(juce::GridItem(selectButton));
  toolbar.items.add(juce::GridItem(zoomOutButton));
  toolbar.items.add(juce::GridItem(zoomInButton));
  toolbar.performLayout({0, 0, getWidth(), 32});
  jassert(sectionLabel.getBounds().getWidth() > 0);
}

MetadataPanel::MetadataPanel() {
  const std::array<const char *, 7> names{
      "File", "Format", "Duration", "Sample rate", "Channels",
      "Sample frames", "Container bits"};

  for (std::size_t i = 0; i < names.size(); ++i) {
    fieldLabels[i].setText(names[i], juce::dontSendNotification);
    fieldLabels[i].setFont(uiFont(16.0f));
    fieldLabels[i].setColour(juce::Label::textColourId, mutedInk);
    fieldLabels[i].setBorderSize(juce::BorderSize<int>(0));
    valueLabels[i].setText("-", juce::dontSendNotification);
    valueLabels[i].setFont(uiFont(16.0f));
    valueLabels[i].setColour(juce::Label::textColourId, ink);
    valueLabels[i].setBorderSize(juce::BorderSize<int>(0));
    addAndMakeVisible(fieldLabels[i]);
    addAndMakeVisible(valueLabels[i]);
  }
}

void MetadataPanel::paint(juce::Graphics &g) {
  g.setColour(ink);
  g.setFont(uiFont(16.0f, "Bold"));
  g.drawText("FILE DETAILS", 0, 0, getWidth(), 32,
             juce::Justification::centredLeft);
  g.setColour(rule);
  g.drawHorizontalLine(40, 0.0f, static_cast<float>(getWidth()));
}

void MetadataPanel::resized() {
  using Px = juce::Grid::Px;
  using Fr = juce::Grid::Fr;

  juce::Grid grid;
  grid.templateColumns = {Px(112), Fr(1)};
  grid.autoRows = Px(28);
  grid.columnGap = Px(12);
  grid.rowGap = Px(8);

  for (std::size_t i = 0; i < fieldLabels.size(); ++i) {
    grid.items.add(juce::GridItem(fieldLabels[i]));
    grid.items.add(juce::GridItem(valueLabels[i]));
  }

  grid.performLayout(getLocalBounds().withTrimmedTop(56));
  jassert(valueLabels.back().getBottom() <= getHeight());
}

void MetadataPanel::showMetadata(const AudioDocument &document) {
  const auto &metadata = document.metadata();
  const std::array<juce::String, 7> values{
      document.file().getFileName(),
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

  valueLabels[0].setTooltip(document.file().getFileName());
  valueLabels[0].setMinimumHorizontalScale(1.0f);
}

TransportControls::TransportControls() {
  for (auto *button : {&playButton, &pauseButton}) {
    button->setLookAndFeel(&squareButtonLookAndFeel());
    button->setColour(juce::TextButton::buttonColourId, ink);
    button->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
  }

  playButton.onClick = [this] {
    if (onPlay)
      onPlay();
  };
  pauseButton.onClick = [this] {
    if (onPause)
      onPause();
  };

  seekSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  seekSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  seekSlider.setEnabled(false);
  seekSlider.setColour(juce::Slider::trackColourId, rule);
  seekSlider.setColour(juce::Slider::thumbColourId, signalRed);
  seekSlider.setColour(juce::Slider::backgroundColourId, rule);
  seekSlider.onValueChange = [this] {
    if (onSeek && durationSeconds > 0.0)
      onSeek(seekSlider.getValue());
  };

  positionLabel.setText("-- / --", juce::dontSendNotification);
  positionLabel.setFont(uiFont(16.0f));
  positionLabel.setColour(juce::Label::textColourId, mutedInk);
  positionLabel.setBorderSize(juce::BorderSize<int>(0));

  addAndMakeVisible(playButton);
  addAndMakeVisible(pauseButton);
  addAndMakeVisible(seekSlider);
  addAndMakeVisible(positionLabel);
  setPlaying(false);
}

void TransportControls::resized() {
  playButton.setBounds(0, 0, 80, getHeight());
  pauseButton.setBounds(88, 0, 80, getHeight());
  seekSlider.setBounds(192, 7, getWidth() - 192 - 200, getHeight() - 14);
  positionLabel.setBounds(getWidth() - 176, 8, 176, getHeight() - 16);
}

void TransportControls::setDuration(double seconds) {
  durationSeconds = juce::jmax(0.0, seconds);
  seekSlider.setRange(0.0, durationSeconds, 0.01);
  seekSlider.setEnabled(durationSeconds > 0.0);
  setPosition(0.0);
  setPlaying(false);
}

void TransportControls::setPosition(double seconds) {
  const auto position = juce::jlimit(0.0, durationSeconds, seconds);
  seekSlider.setValue(position, juce::dontSendNotification);
  if (durationSeconds > 0.0) {
    positionLabel.setText(formatTime(position) + " / " +
                              formatTime(durationSeconds),
                          juce::dontSendNotification);
  } else {
    positionLabel.setText("-- / --", juce::dontSendNotification);
  }
}

void TransportControls::setPlaying(bool playing) {
  const auto enablePlay = durationSeconds > 0.0 && !playing;
  const auto enablePause = durationSeconds > 0.0 && playing;

  if (enablePlay && !playButton.isEnabled()) {
    playButton.setEnabled(true);
    playButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
  }
  if (enablePause && !pauseButton.isEnabled()) {
    pauseButton.setEnabled(true);
    pauseButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
  }

  if (enablePause && playButton.hasKeyboardFocus(false))
    pauseButton.grabKeyboardFocus();
  else if (enablePlay && pauseButton.hasKeyboardFocus(false))
    playButton.grabKeyboardFocus();

  if (!enablePlay && playButton.isEnabled()) {
    playButton.setEnabled(false);
    playButton.setMouseCursor(juce::MouseCursor::NormalCursor);
  }
  if (!enablePause && pauseButton.isEnabled()) {
    pauseButton.setEnabled(false);
    pauseButton.setMouseCursor(juce::MouseCursor::NormalCursor);
  }
}

MainComponent::MainComponent() {
  setOpaque(true);
  titleLabel.setText("AudioWorkbench", juce::dontSendNotification);
  titleLabel.setFont(uiFont(36.0f, "Bold"));
  titleLabel.setColour(juce::Label::textColourId, ink);
  titleLabel.setBorderSize(juce::BorderSize<int>(0));

  openButton.setWantsKeyboardFocus(true);
  openButton.setExplicitFocusOrder(1);
  openButton.setLookAndFeel(&squareButtonLookAndFeel());
  openButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
  openButton.setColour(juce::TextButton::buttonColourId, signalRed);
  openButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
  openButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
  openButton.setColour(juce::TextButton::buttonOnColourId, signalRed.darker(0.1f));
  openButton.onClick = [this] { chooseFile(); };

  waveformWorkspace.onSeek = [this](double seconds) { seekTo(seconds); };
  transportControls.onPlay = [this] { startPlayback(); };
  transportControls.onPause = [this] { pausePlayback(); };
  transportControls.onSeek = [this](double seconds) { seekTo(seconds); };

  addAndMakeVisible(titleLabel);
  addAndMakeVisible(openButton);
  addAndMakeVisible(waveformWorkspace);
  addAndMakeVisible(metadataPanel);
  addAndMakeVisible(transportControls);
  setWantsKeyboardFocus(true);
  setSize(1120, 720);
}

MainComponent::~MainComponent() {
  stopTimer();
  playbackController.pause();
}

void MainComponent::paint(juce::Graphics &g) {
  g.fillAll(paper);

  g.setColour(rule);
  g.drawHorizontalLine(96, 32.0f, static_cast<float>(getWidth() - 32));
  g.drawHorizontalLine(getHeight() - 104, 32.0f,
                       static_cast<float>(getWidth() - 32));

  const auto dividerX = metadataPanel.getX() - 16;
  g.drawVerticalLine(dividerX, static_cast<float>(waveformWorkspace.getY()),
                     static_cast<float>(waveformWorkspace.getBottom()));
}

void MainComponent::paintOverChildren(juce::Graphics &g) {
  if (openButton.hasKeyboardFocus(true)) {
    g.setColour(ink);
    g.drawRect(openButton.getBounds().expanded(3), 2);
  }
}

bool MainComponent::keyPressed(const juce::KeyPress &key) {
  if (key.getKeyCode() != juce::KeyPress::spaceKey)
    return false;

  if (spaceKeyDown)
    return true;
  if (key.getModifiers().isAnyModifierKeyDown())
    return false;

  spaceKeyDown = true;
  if (fileChooser == nullptr && currentDocument)
    togglePlayback();
  return true;
}

bool MainComponent::keyStateChanged(bool) {
  if (!juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::spaceKey))
    spaceKeyDown = false;
  return false;
}

void MainComponent::focusOfChildComponentChanged(FocusChangeType) {
  if (!hasKeyboardFocus(true))
    spaceKeyDown = false;
}

void MainComponent::resized() {
  using Px = juce::Grid::Px;
  using Fr = juce::Grid::Fr;

  const auto contentWidth = getWidth() - 64;
  jassert(contentWidth > 0);

  juce::Grid header;
  header.templateColumns = {Fr(1), Px(136)};
  header.templateRows = {Px(48)};
  header.columnGap = Px(24);
  header.items.add(juce::GridItem(titleLabel));
  header.items.add(juce::GridItem(openButton));
  header.performLayout({32, 24, contentWidth, 48});

  juce::Grid workspace;
  workspace.templateColumns = {Fr(2), Px(288)};
  workspace.templateRows = {Fr(1)};
  workspace.columnGap = Px(32);
  workspace.items.add(juce::GridItem(waveformWorkspace));
  workspace.items.add(juce::GridItem(metadataPanel));
  const auto workspaceHeight = getHeight() - 120 - 128;
  workspace.performLayout({32, 120, contentWidth, workspaceHeight});

  transportControls.setBounds(32, getHeight() - 80, contentWidth, 40);

  jassert(waveformWorkspace.getBounds().getWidth() > 0);
  jassert(metadataPanel.getBounds().getHeight() > 0);
  jassert(transportControls.getWidth() > 0);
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
    juce::NativeMessageBox::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon, "Could not open audio file",
        *error);
    return;
  }

  auto candidate = std::get<AudioDocument>(std::move(result));
  if (const auto error = playbackController.prepareSource(candidate.file())) {
    juce::NativeMessageBox::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon,
        "Could not prepare audio playback", *error);
    return;
  }

  playbackController.activatePreparedSource();
  currentDocument = std::move(candidate);
  metadataPanel.showMetadata(*currentDocument);
  const auto duration = currentDocument->metadata().durationSeconds();
  waveformWorkspace.setDuration(duration);
  transportControls.setDuration(duration);
  startTimerHz(30);
  timerCallback();
}

void MainComponent::seekTo(double seconds) {
  if (!currentDocument || !std::isfinite(seconds))
    return;

  const auto duration = currentDocument->metadata().durationSeconds();
  const auto position = juce::jlimit(0.0, duration, seconds);
  playbackController.seek(position);
  transportControls.setPosition(position);
  waveformWorkspace.setPlayhead(position);
}

void MainComponent::startPlayback() {
  if (!currentDocument)
    return;

  if (const auto error = playbackController.play()) {
    juce::NativeMessageBox::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon, "Could not start playback",
        *error);
  }
  timerCallback();
}

void MainComponent::pausePlayback() {
  playbackController.pause();
  timerCallback();
}

void MainComponent::togglePlayback() {
  if (playbackController.isPlaying())
    pausePlayback();
  else
    startPlayback();
}

void MainComponent::timerCallback() {
  if (!currentDocument)
    return;

  const auto duration = currentDocument->metadata().durationSeconds();
  auto position = playbackController.positionSeconds();
  if (!std::isfinite(position))
    position = 0.0;
  position = juce::jlimit(0.0, duration, position);

  const auto playing = playbackController.isPlaying();

  transportControls.setPlaying(playing);
  transportControls.setPosition(position);
  waveformWorkspace.setPlayhead(position);
}
