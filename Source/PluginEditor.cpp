#include "PluginEditor.h"

using namespace dl::ui;
namespace L = dl::lang;

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colours::bg);
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, colours::panel);
    setColour (juce::ComboBox::outlineColourId, colours::panelEdge);
    setColour (juce::ComboBox::textColourId, colours::text);
    setColour (juce::ComboBox::arrowColourId, colours::dim);
    setColour (juce::PopupMenu::backgroundColourId, colours::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::orange.withAlpha (0.35f));
    setColour (juce::TextButton::textColourOffId, colours::text);
    setColour (juce::TextButton::textColourOnId, colours::bg);
    setColour (juce::ToggleButton::textColourId, colours::text);
    setColour (juce::TooltipWindow::backgroundColourId, colours::panel);
    setColour (juce::TooltipWindow::textColourId, colours::text);
    setColour (juce::TooltipWindow::outlineColourId, colours::panelEdge);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r  = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto  c  = b.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - 4.0f, r - 4.0f, 0.0f, start, end, true);
    g.setColour (colours::panelEdge);
    g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r - 4.0f, r - 4.0f, 0.0f, start, angle, true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float ir = r - 12.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2f38), c.x, c.y - ir,
                                             juce::Colour (0xff15181d), c.x, c.y + ir, false));
    g.fillEllipse (c.x - ir, c.y - ir, ir * 2.0f, ir * 2.0f);
    g.setColour (colours::panelEdge.brighter (0.2f));
    g.drawEllipse (c.x - ir, c.y - ir, ir * 2.0f, ir * 2.0f, 1.0f);

    const juce::Point<float> tip (c.x + (ir - 6.0f) * std::sin (angle), c.y - (ir - 6.0f) * std::cos (angle));
    const juce::Point<float> mid (c.x + ir * 0.35f * std::sin (angle), c.y - ir * 0.35f * std::cos (angle));
    g.setColour (accent);
    g.drawLine ({ mid, tip }, 3.0f);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto fill = on ? b.findColour (juce::TextButton::buttonOnColourId) : colours::panel;
    if (over) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? fill.brighter (0.2f) : colours::panelEdge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    g.setColour (on ? accent.withAlpha (0.18f) : (over ? colours::panel.brighter (0.06f) : colours::panel));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? accent : colours::panelEdge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    auto led = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.34f);
    g.setColour (on ? accent : colours::panelEdge.brighter (0.3f));
    g.fillEllipse (led);

    g.setColour (on ? colours::text : colours::dim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (b.getButtonText(), r.withTrimmedRight (8.0f), juce::Justification::centredLeft);
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, juce::Colour c, const juce::String& suffix)
    : att (s, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    slider.setTextValueSuffix (suffix);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setNumDecimalPlacesToDisplay (0);
    slider.setDoubleClickReturnValue (true, (double) s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
    addAndMakeVisible (slider);

    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, c.interpolatedWith (colours::text, 0.45f));
    addAndMakeVisible (label);
}

void Knob::setText (const juce::String& name, const juce::String& tip)
{
    // toUpperCase() is locale dependent for accented letters, so map them explicitly
    auto up = name.toUpperCase();
    const char* pairs[][2] = { { "á", "Á" }, { "à", "À" }, { "â", "Â" }, { "ã", "Ã" }, { "é", "É" }, { "ê", "Ê" },
                               { "í", "Í" }, { "ó", "Ó" }, { "ô", "Ô" }, { "õ", "Õ" }, { "ú", "Ú" }, { "ç", "Ç" } };
    for (auto& pr : pairs)
        up = up.replace (juce::String::fromUTF8 (pr[0]), juce::String::fromUTF8 (pr[1]));
    label.setText (up, juce::dontSendNotification);
    slider.setTooltip (tip);
    label.setTooltip (tip);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (20));
    slider.setBounds (r);
}

//==============================================================================
float SpectrumView::xForFreq (float f) const
{
    return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
}

float SpectrumView::yForDb (float db) const
{
    constexpr float top = 0.0f, bottom = -96.0f;
    return juce::jmap (juce::jlimit (bottom, top, db), top, bottom, 4.0f, (float) getHeight() - 4.0f);
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 8.0f);

    // grid
    g.setFont (juce::FontOptions (11.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xForFreq (f);
        g.setColour (colours::panelEdge.withAlpha (0.7f));
        g.drawVerticalLine ((int) x, 4.0f, r.getBottom() - 4.0f);
        g.setColour (colours::dim);
        g.drawText (f >= 1000.0f ? juce::String (f / 1000.0f, 0) + "k" : juce::String ((int) f),
                    (int) x + 3, getHeight() - 18, 40, 14, juce::Justification::left);
    }
    for (float db : { -12.0f, -24.0f, -48.0f, -72.0f })
    {
        const float y = yForDb (db);
        g.setColour (colours::panelEdge.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, 4.0f, r.getRight() - 4.0f);
        g.setColour (colours::dim);
        g.drawText (juce::String ((int) db), 6, (int) y - 14, 40, 13, juce::Justification::left);
    }

    // spectrum
    juce::Path line, fill;
    for (int i = 0; i < dl::kDisplayPoints; ++i)
    {
        const float x = (float) getWidth() * (float) i / (float) (dl::kDisplayPoints - 1);
        const float y = yForDb (proc.feedback.display[(size_t) i].load());
        if (i == 0) { line.startNewSubPath (x, y); fill.startNewSubPath (x, r.getBottom()); fill.lineTo (x, y); }
        else        { line.lineTo (x, y); fill.lineTo (x, y); }
    }
    fill.lineTo (r.getRight(), r.getBottom());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (colours::teal.withAlpha (0.28f), 0.0f, 0.0f,
                                             colours::teal.withAlpha (0.02f), 0.0f, r.getBottom(), false));
    g.fillPath (fill);
    g.setColour (colours::teal.withAlpha (0.9f));
    g.strokePath (line, juce::PathStrokeType (1.4f));

    // notches
    int count = 0;
    for (int i = 0; i < dl::kMaxNotches; ++i)
    {
        const float f = proc.feedback.notchFreq[(size_t) i].load();
        if (f <= 0.0f) continue;
        ++count;
        const float depth = proc.feedback.notchDepth[(size_t) i].load();
        const float x = xForFreq (f);
        const float y0 = yForDb (0.0f), y1 = yForDb (depth * 2.0f);
        g.setColour (colours::orange.withAlpha (0.25f));
        g.fillRect (juce::Rectangle<float> (x - 3.0f, y0, 6.0f, y1 - y0));
        g.setColour (colours::orange);
        g.drawLine (x, y0, x, y1, 2.0f);
        juce::Path tri;
        tri.addTriangle (x - 5.0f, y1, x + 5.0f, y1, x, y1 + 7.0f);
        g.fillPath (tri);
        g.setFont (juce::FontOptions (10.5f));
        const juce::String txt = f >= 1000.0f ? juce::String (f / 1000.0f, 2) + "k" : juce::String ((int) std::round (f));
        g.drawText (txt, (int) x - 30, (int) y1 + 8, 60, 12, juce::Justification::centred);
    }

    g.setColour (colours::text.withAlpha (0.85f));
    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    g.drawText (notchesLabel + ": " + juce::String (count) + " / " + juce::String (dl::kMaxNotches),
                getLocalBounds().reduced (12, 8), juce::Justification::topRight);

    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
}

//==============================================================================
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto cap = r.removeFromBottom (16.0f);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (caption, cap, juce::Justification::centred);

    r = r.reduced (4.0f, 2.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 3.0f);

    if (reduction)
    {
        const float frac = juce::jlimit (0.0f, 1.0f, -level / 30.0f);
        g.setColour (colours::violet);
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * frac), 3.0f);
    }
    else
    {
        const float frac = juce::jlimit (0.0f, 1.0f, (level + 60.0f) / 60.0f);
        auto bar = r.withTop (r.getBottom() - r.getHeight() * frac);
        g.setGradientFill (juce::ColourGradient (colours::red, r.getX(), r.getY(),
                                                 colours::green, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (bar, 3.0f);
    }
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

//==============================================================================
DeLarsenEditor::DeLarsenEditor (DeLarsenProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      feedbackKnob (p.apvts, "feedback",    colours::orange, " %"),
      sensKnob     (p.apvts, "sensitivity", colours::orange.withRotatedHue (0.05f), " %"),
      cleanKnob    (p.apvts, "clean",       colours::teal,   " %"),
      dereverbKnob (p.apvts, "dereverb",    colours::violet, " %"),
      outputKnob   (p.apvts, "output",      colours::text.darker (0.25f), " dB"),
      spectrum (p),
      bypassAtt (p.apvts, "bypass", bypassButton),
      holdAtt   (p.apvts, "hold",   holdButton)
{
    setLookAndFeel (&lnf);

    for (auto* k : { &feedbackKnob, &sensKnob, &cleanKnob, &dereverbKnob, &outputKnob })
        addAndMakeVisible (k);
    addAndMakeVisible (spectrum);
    for (auto* m : { &inMeter, &grMeter, &outMeter })
        addAndMakeVisible (m);

    languageBox.addItem (juce::String::fromUTF8 ("Portugu\xc3\xaas"), 1);
    languageBox.addItem ("English", 2);
    languageBox.setSelectedId (proc.getLanguage() + 1, juce::dontSendNotification);
    languageBox.onChange = [this] { proc.setLanguage (languageBox.getSelectedId() - 1); applyLanguage(); };
    addAndMakeVisible (languageBox);
    languageLabel.setJustificationType (juce::Justification::centredRight);
    languageLabel.setColour (juce::Label::textColourId, colours::dim);
    addAndMakeVisible (languageLabel);

    bypassButton.setColour (juce::ToggleButton::tickColourId, colours::red);
    holdButton.setColour (juce::ToggleButton::tickColourId, colours::orange);
    addAndMakeVisible (bypassButton);
    addAndMakeVisible (holdButton);

    resetButton.onClick = [this] { proc.feedback.requestReset(); };
    addAndMakeVisible (resetButton);

    for (auto* b : { &liveButton, &qualityButton })
    {
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::buttonOnColourId, colours::teal);
        addAndMakeVisible (b);
    }
    liveButton.onClick    = [this] { setMode (0); };
    qualityButton.onClick = [this] { setMode (1); };

    statusLabel.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);
    latencyLabel.setColour (juce::Label::textColourId, colours::dim);
    latencyLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (latencyLabel);

    applyLanguage();
    setResizable (true, true);
    setResizeLimits (760, 500, 1600, 1000);
    setSize (900, 560);
    startTimerHz (30);
}

DeLarsenEditor::~DeLarsenEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DeLarsenEditor::setMode (int m)
{
    if (auto* param = proc.apvts.getParameter ("mode"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) m));
        param->endChangeGesture();
    }
}

void DeLarsenEditor::applyLanguage()
{
    const int l = proc.getLanguage();
    feedbackKnob.setText (L::tr (l, "feedback"),    L::tr (l, "tipFeedback"));
    sensKnob.setText     (L::tr (l, "sensitivity"), L::tr (l, "tipSens"));
    cleanKnob.setText    (L::tr (l, "clean"),       L::tr (l, "tipClean"));
    dereverbKnob.setText (L::tr (l, "dereverb"),    L::tr (l, "tipDereverb"));
    outputKnob.setText   (L::tr (l, "output"),      L::tr (l, "tipOutput"));

    languageLabel.setText (L::tr (l, "language"), juce::dontSendNotification);
    bypassButton.setButtonText (L::tr (l, "bypass"));
    holdButton.setButtonText (L::tr (l, "hold"));
    holdButton.setTooltip (L::tr (l, "tipHold"));
    resetButton.setButtonText (L::tr (l, "reset"));
    resetButton.setTooltip (L::tr (l, "tipReset"));
    liveButton.setButtonText (L::tr (l, "modeLive"));
    liveButton.setTooltip (L::tr (l, "tipLive"));
    qualityButton.setButtonText (L::tr (l, "modeQuality"));
    qualityButton.setTooltip (L::tr (l, "tipQuality"));
    spectrum.notchesLabel = L::tr (l, "notches");
    inMeter.caption  = L::tr (l, "in");
    grMeter.caption  = L::tr (l, "gr");
    outMeter.caption = L::tr (l, "out");
    lastEventCounter = -1;   // refresh status text
    repaint();
}

void DeLarsenEditor::timerCallback()
{
    const int l = proc.getLanguage();
    const int mode = proc.currentMode.load();
    liveButton.setToggleState (mode == 0, juce::dontSendNotification);
    qualityButton.setToggleState (mode == 1, juce::dontSendNotification);

    const double ms = 1000.0 * proc.getLatencySamples() / juce::jmax (1.0, proc.getSampleRate());
    latencyLabel.setText (L::tr (l, "latency") + ": " + juce::String (ms, 1) + " ms", juce::dontSendNotification);

    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const int ev = proc.feedback.eventCounter.load();
    if (ev != lastEventCounter)
    {
        if (lastEventCounter >= 0 && ev != 0) lastEventTime = now;
        lastEventCounter = ev;
    }

    if (bypassButton.getToggleState())
    {
        statusLabel.setColour (juce::Label::textColourId, colours::red);
        statusLabel.setText (L::tr (l, "bypassed"), juce::dontSendNotification);
    }
    else if (now - lastEventTime < 3.0)
    {
        const float f = proc.feedback.lastEventFreq.load();
        const juce::String fs = f >= 1000.0f ? juce::String (f / 1000.0f, 2) + " kHz" : juce::String ((int) std::round (f)) + " Hz";
        statusLabel.setColour (juce::Label::textColourId, colours::orange);
        statusLabel.setText (L::tr (l, "suppressed") + " " + fs, juce::dontSendNotification);
    }
    else
    {
        statusLabel.setColour (juce::Label::textColourId, colours::green);
        statusLabel.setText (L::tr (l, "listening"), juce::dontSendNotification);
    }

    inMeter.set (proc.inLevelDb.load(), false);
    outMeter.set (proc.outLevelDb.load(), false);
    const float gr = mode == 1 ? proc.spectralCleaner.reductionDb.load() : proc.liveCleaner.reductionDb.load();
    grMeter.set (gr, true);
    spectrum.repaint();
}

void DeLarsenEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::bg);

    auto header = getLocalBounds().removeFromTop (64).reduced (20, 10);
    g.setColour (colours::text);
    const juce::Font titleFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.setFont (titleFont);
    const int wDe = (int) std::ceil (juce::GlyphArrangement::getStringWidth (titleFont, "De"));
    const int wLa = (int) std::ceil (juce::GlyphArrangement::getStringWidth (titleFont, "Larsen"));
    g.drawText ("De", header.removeFromLeft (wDe), juce::Justification::centredLeft);
    g.setColour (colours::orange);
    g.drawText ("Larsen", header.removeFromLeft (wLa + 18), juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (L::tr (proc.getLanguage(), "tagline"), header.withTrimmedRight (320), juce::Justification::centredLeft);

    g.setColour (colours::panelEdge);
    g.drawHorizontalLine (64, 0.0f, (float) getWidth());
}

void DeLarsenEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (64).reduced (20, 16);
    bypassButton.setBounds (header.removeFromRight (100));
    header.removeFromRight (12);
    languageBox.setBounds (header.removeFromRight (120));
    languageLabel.setBounds (header.removeFromRight (80));

    r = r.reduced (20, 12);

    auto knobs = r.removeFromBottom (170);
    r.removeFromBottom (8);
    auto controls = r.removeFromBottom (34);
    r.removeFromBottom (10);

    auto meters = r.removeFromRight (108);
    r.removeFromRight (10);
    spectrum.setBounds (r);
    const int mw = meters.getWidth() / 3;
    inMeter.setBounds (meters.removeFromLeft (mw));
    grMeter.setBounds (meters.removeFromLeft (mw));
    outMeter.setBounds (meters);

    liveButton.setBounds (controls.removeFromLeft (120));
    controls.removeFromLeft (4);
    qualityButton.setBounds (controls.removeFromLeft (120));
    controls.removeFromLeft (16);
    resetButton.setBounds (controls.removeFromRight (130));
    controls.removeFromRight (8);
    holdButton.setBounds (controls.removeFromRight (150));
    controls.removeFromRight (8);
    latencyLabel.setBounds (controls.removeFromRight (130));
    statusLabel.setBounds (controls);

    const int kw = knobs.getWidth() / 5;
    for (auto* k : { &feedbackKnob, &sensKnob, &cleanKnob, &dereverbKnob, &outputKnob })
        k->setBounds (knobs.removeFromLeft (kw).reduced (6, 0));
}
