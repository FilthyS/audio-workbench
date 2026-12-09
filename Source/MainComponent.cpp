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
constexpr int selectionDragThresholdPx = 6;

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

WaveformView::WaveformView() {
  formatManager.registerBasicFormats();
  thumbnail.addChangeListener(this);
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
    button->setColour(juce::TextButton::buttonColourId, ink);
    button->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
  }
  setWantsKeyboardFocus(true);
  selectButton.setEnabled(false);
  zoomOutButton.setEnabled(false);
  zoomInButton.setEnabled(false);
  selectButton.setButtonText("Clear");
  selectButton.onClick = [this] { clearSelection(); };
  zoomOutButton.onClick = [this] { zoomBy(2.0); };
  zoomInButton.onClick = [this] { zoomBy(0.5); };
}

WaveformView::~WaveformView() {
  thumbnail.removeChangeListener(this);
  thumbnail.clear();
}

void WaveformView::setSource(const juce::File &file, double seconds,
                             int channelCount) {
  clearSelection();
  dragStartSeconds.reset();
  durationSeconds = seconds;
  visibleStartSeconds = 0.0;
  visibleEndSeconds = seconds;
  playheadSeconds = 0.0;
  sourceChannelCount = channelCount;
  sourceAvailable = thumbnail.setSource(new juce::FileInputSource(file));
  zoomInButton.setEnabled(sourceAvailable && seconds > 0.0);
  zoomOutButton.setEnabled(false);
  zoomInButton.setMouseCursor(sourceAvailable && seconds > 0.0
                                  ? juce::MouseCursor::PointingHandCursor
                                  : juce::MouseCursor::NormalCursor);
  zoomOutButton.setMouseCursor(juce::MouseCursor::NormalCursor);
  repaint();
}

void WaveformView::clearSelection() {
  selection.reset();
  if (selectButton.hasKeyboardFocus(false))
    focusWaveform();
  selectButton.setEnabled(false);
  selectButton.setMouseCursor(juce::MouseCursor::NormalCursor);
  repaint();
}

void WaveformView::setPlayhead(double seconds) {
  const auto position = durationSeconds.has_value()
                            ? juce::jlimit(0.0, *durationSeconds, seconds)
                            : 0.0;
  if (position != playheadSeconds) {
    playheadSeconds = position;
    repaint();
  }
}

void WaveformView::changeListenerCallback(juce::ChangeBroadcaster *) {
  repaint();
}

void WaveformView::focusWaveform() {
  grabKeyboardFocus();
}

juce::Rectangle<int> WaveformView::plotBounds() const {
  return {0, 64, getWidth(), juce::jmax(0, getHeight() - 116)};
}

double WaveformView::timeAtX(int x) const {
  const auto bounds = plotBounds();
  const auto width = juce::jmax(1, bounds.getWidth() - 1);
  const auto proportion = juce::jlimit(
      0.0, 1.0, static_cast<double>(x - bounds.getX()) / width);
  return visibleStartSeconds + proportion *
      (visibleEndSeconds - visibleStartSeconds);
}

int WaveformView::xAtTime(double seconds) const {
  const auto bounds = plotBounds();
  const auto range = visibleEndSeconds - visibleStartSeconds;
  if (range <= 0.0)
    return bounds.getX();
  const auto proportion = juce::jlimit(
      0.0, 1.0, (seconds - visibleStartSeconds) / range);
  return bounds.getX() + juce::roundToInt(
      proportion * juce::jmax(0, bounds.getWidth() - 1));
}

void WaveformView::mouseDown(const juce::MouseEvent &event) {
  if (event.mods.isLeftButtonDown() && durationSeconds && sourceAvailable &&
      plotBounds().contains(event.getPosition())) {
    focusWaveform();
    dragStartSeconds = timeAtX(event.x);
    clearSelection();
  }
}

void WaveformView::mouseDrag(const juce::MouseEvent &event) {
  if (!event.mods.isLeftButtonDown() || !event.mouseWasDraggedSinceMouseDown() ||
      !dragStartSeconds || !durationSeconds)
    return;

  if (std::abs(event.getDistanceFromDragStartX()) < selectionDragThresholdPx) {
    clearSelection();
    return;
  }

  updateSelectionAt(event.x);
}

void WaveformView::updateSelectionAt(int x) {
  if (!dragStartSeconds || !durationSeconds)
    return;
  const auto current = timeAtX(x);
  const auto first = juce::jlimit(0.0, *durationSeconds, *dragStartSeconds);
  const auto second = juce::jlimit(0.0, *durationSeconds, current);
  if (first != second)
    selection = juce::Range<double>(juce::jmin(first, second),
                                    juce::jmax(first, second));
  else
    selection.reset();
  selectButton.setEnabled(selection.has_value());
  selectButton.setMouseCursor(selection ? juce::MouseCursor::PointingHandCursor
                                        : juce::MouseCursor::NormalCursor);
  repaint();
}

void WaveformView::mouseUp(const juce::MouseEvent &event) {
  if (!dragStartSeconds)
    return;

  if (event.mouseWasDraggedSinceMouseDown() &&
      std::abs(event.getDistanceFromDragStartX()) >= selectionDragThresholdPx) {
    updateSelectionAt(event.x);
    dragStartSeconds.reset();
    return;
  }

  dragStartSeconds.reset();
  clearSelection();
  if (durationSeconds && sourceAvailable && plotBounds().contains(event.getPosition()) && onSeek)
    onSeek(timeAtX(event.x));
}

void WaveformView::zoomBy(double factor) {
  if (!durationSeconds || !sourceAvailable || *durationSeconds <= 0.0)
    return;
  const auto currentRange = visibleEndSeconds - visibleStartSeconds;
  const auto newRange = juce::jlimit(*durationSeconds / 64.0,
                                     *durationSeconds, currentRange * factor);
  const auto center = selection ? selection->getStart() + selection->getLength() * 0.5
      : (playheadSeconds >= visibleStartSeconds && playheadSeconds <= visibleEndSeconds
             ? playheadSeconds
             : (visibleStartSeconds + visibleEndSeconds) * 0.5);
  visibleStartSeconds = juce::jlimit(0.0, *durationSeconds - newRange,
                                     center - newRange * 0.5);
  visibleEndSeconds = visibleStartSeconds + newRange;
  const auto canZoomOut = newRange < *durationSeconds;
  const auto canZoomIn = newRange > *durationSeconds / 64.0;
  if ((!canZoomOut && zoomOutButton.hasKeyboardFocus(false)) ||
      (!canZoomIn && zoomInButton.hasKeyboardFocus(false)))
    focusWaveform();
  zoomOutButton.setEnabled(canZoomOut);
  zoomInButton.setEnabled(canZoomIn);
  zoomOutButton.setMouseCursor(canZoomOut ? juce::MouseCursor::PointingHandCursor
                                          : juce::MouseCursor::NormalCursor);
  zoomInButton.setMouseCursor(canZoomIn ? juce::MouseCursor::PointingHandCursor
                                        : juce::MouseCursor::NormalCursor);
  repaint();
}

void WaveformView::paint(juce::Graphics &g) {
  g.setColour(rule);
  g.drawHorizontalLine(40, 0.0f, static_cast<float>(getWidth()));

  const auto plot = plotBounds();
  const auto chartTop = plot.getY();
  const auto axisY = plot.getBottom();
  const auto chartHeight = axisY - chartTop;
  if (chartHeight <= 0)
    return;

  const auto labelHeight = 20;
  const auto top = static_cast<float>(chartTop);
  const auto bottom = static_cast<float>(axisY);
  const auto tickX = [&plot](int tick) {
    return plot.getX() + juce::roundToInt(
        static_cast<double>(juce::jmax(0, plot.getWidth() - 1)) * tick / 4.0);
  };

  g.setColour(gridLine);
  for (int i = 0; i <= 4; ++i) {
    g.drawVerticalLine(tickX(i), top, bottom);
  }
  g.drawHorizontalLine(static_cast<int>((top + bottom) * 0.5f),
                        static_cast<float>(plot.getX()),
                        static_cast<float>(plot.getRight()));

  if (durationSeconds.has_value()) {
    if (selection && !selection->isEmpty()) {
      const auto left = xAtTime(selection->getStart());
      const auto right = xAtTime(selection->getEnd());
      g.setColour(signalRed.withAlpha(0.10f));
      g.fillRect(left, chartTop, juce::jmax(1, right - left), axisY - chartTop);
      g.setColour(signalRed.withAlpha(0.55f));
      g.drawVerticalLine(left, top, bottom);
      g.drawVerticalLine(right, top, bottom);
      const auto selectionText = juce::String(selection->getStart(), 3) + " s - " +
          juce::String(selection->getEnd(), 3) + " s  |  " +
          juce::String(selection->getLength(), 3) + " s";
      const auto readoutFont = uiFont(14.0f);
      const auto readoutStrip = juce::Rectangle<float>(
          0.0f, 40.0f, static_cast<float>(getWidth()),
          static_cast<float>(chartTop - 40));
      juce::GlyphArrangement readoutGlyphs;
      readoutGlyphs.addLineOfText(readoutFont, selectionText, 0.0f, 0.0f);
      juce::Path readoutPath;
      readoutGlyphs.createPath(readoutPath);
      const auto glyphBounds = readoutPath.getBounds();
      readoutPath.applyTransform(juce::AffineTransform::translation(
          readoutStrip.getCentreX() - glyphBounds.getCentreX(),
          readoutStrip.getCentreY() - glyphBounds.getCentreY()));
      g.setColour(mutedInk);
      g.fillPath(readoutPath);
    }

    if (sourceAvailable && thumbnail.getNumChannels() > 0) {
      const auto channels = sourceChannelCount > 0 ? sourceChannelCount
                                                   : thumbnail.getNumChannels();
      const auto laneCount = juce::jlimit(1, 2, channels);
      const auto lanes = plotBounds();
      const auto laneHeight = lanes.getHeight() / laneCount;
      const auto waveformColour = juce::Colour(0xff626a70);
      for (int lane = 0; lane < laneCount; ++lane) {
        const auto laneArea = juce::Rectangle<int>(lanes.getX(),
                                                   lanes.getY() + lane * laneHeight,
                                                   lanes.getWidth(), laneHeight);
        g.setColour(waveformColour);
        thumbnail.drawChannel(g, laneArea, visibleStartSeconds,
                              visibleEndSeconds,
                              juce::jmin(lane, thumbnail.getNumChannels() - 1),
                              0.9f);
        if (lane > 0) {
          g.setColour(gridLine);
          g.drawHorizontalLine(laneArea.getY(),
                               static_cast<float>(plot.getX()),
                               static_cast<float>(plot.getRight()));
        }
      }
    }

  }

  g.setColour(ink);
  g.fillRect(plot.getX(), chartTop, plot.getWidth(), 2);
  g.fillRect(plot.getX(), axisY - 2, plot.getWidth(), 2);
  for (int i = 0; i <= 4; ++i) {
    g.fillRect(tickX(i), chartTop + 2, 1, 6);
    g.fillRect(tickX(i), axisY - 8, 1, 6);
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
  const auto half = (visibleStartSeconds + visibleEndSeconds) * 0.5;
  g.drawText(formatTime(visibleStartSeconds), 0, axisY + 4, 84, labelHeight - 4,
             juce::Justification::centredLeft);
  g.drawText(formatTime(half), getWidth() / 2 - 42, axisY + 4, 84,
             labelHeight - 4, juce::Justification::centred);
  g.drawText(formatTime(visibleEndSeconds), getWidth() - 84, axisY + 4, 84,
             labelHeight - 4, juce::Justification::centredRight);

  if (!sourceAvailable) {
    g.setColour(mutedInk.withAlpha(0.75f));
    g.drawText("Waveform unavailable", 0, chartTop,
               getWidth(), chartHeight - labelHeight,
               juce::Justification::centred);
  } else if (!thumbnail.isFullyLoaded()) {
    g.setColour(mutedInk.withAlpha(0.75f));
    g.drawText("Scanning waveform...", 0, chartTop,
               getWidth(), chartHeight - labelHeight,
               juce::Justification::centred);
  }

  if (durationSeconds.has_value() &&
      playheadSeconds >= visibleStartSeconds &&
      playheadSeconds <= visibleEndSeconds) {
    const auto playheadX = juce::jlimit(
        plot.getX(), plot.getRight() - 2, xAtTime(playheadSeconds) - 1);
    g.setColour(signalRed);
    g.fillRect(playheadX, plot.getY(), 2, plot.getHeight() + 1);
  }
}

void WaveformView::resized() {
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
  const std::array<const char *, 9> names{
      "File", "Format", "File size", "Duration", "Avg. bitrate",
      "Sample rate", "Channels", "Sample frames", "Container bits"};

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
  grid.autoRows = Px(24);
  grid.columnGap = Px(12);
  grid.rowGap = Px(4);

  for (std::size_t i = 0; i < fieldLabels.size(); ++i) {
    grid.items.add(juce::GridItem(fieldLabels[i]));
    grid.items.add(juce::GridItem(valueLabels[i]));
  }

  grid.performLayout(getLocalBounds().withTrimmedTop(56));
  jassert(valueLabels.back().getBottom() <= getHeight());
}

void MetadataPanel::showMetadata(const AudioDocument &document) {
  const auto &metadata = document.metadata();
  const std::array<juce::String, 9> values{
      document.file().getFileName(),
      metadata.format == AudioFormat::wav ? "WAV" : "MP3",
      juce::String(metadata.fileSizeBytes / 1024.0, 1) + " KiB",
      juce::String(metadata.durationSeconds(), 3) + " s",
      juce::String(metadata.averageBitrateKbps(), 1) + " kbit/s",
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

  waveformView.onSeek = [this](double seconds) { seekTo(seconds); };
  transportControls.onPlay = [this] { startPlayback(); };
  transportControls.onPause = [this] { pausePlayback(); };
  transportControls.onSeek = [this](double seconds) { seekTo(seconds); };

  addAndMakeVisible(titleLabel);
  addAndMakeVisible(openButton);
  addAndMakeVisible(waveformView);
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
  g.drawVerticalLine(dividerX, static_cast<float>(waveformView.getY()),
                     static_cast<float>(waveformView.getBottom()));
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
  workspace.items.add(juce::GridItem(waveformView));
  workspace.items.add(juce::GridItem(metadataPanel));
  const auto workspaceHeight = getHeight() - 120 - 128;
  workspace.performLayout({32, 120, contentWidth, workspaceHeight});

  transportControls.setBounds(32, getHeight() - 80, contentWidth, 40);

  jassert(waveformView.getBounds().getWidth() > 0);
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
  waveformView.setSource(currentDocument->file(), duration,
                         currentDocument->metadata().channelCount);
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
  waveformView.setPlayhead(position);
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
  waveformView.setPlayhead(position);
}
