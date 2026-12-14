#include "PluginEditor.h"
#include "Presets.h"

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
NumberField::NumberField (juce::RangedAudioParameter& p, juce::Colour accent, juce::String pre)
    : param (p), prefix (std::move (pre)),
      att (p, [this] (float v) { refresh (v); }, nullptr)
{
    setEditable (true, true, false);
    setJustificationType (juce::Justification::centred);
    setFont (juce::FontOptions (12.5f, juce::Font::bold));
    setColour (juce::Label::backgroundColourId, colours::panel);
    setColour (juce::Label::outlineColourId, accent.withAlpha (0.55f));
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::Label::backgroundWhenEditingColourId, colours::bg);
    setColour (juce::Label::textWhenEditingColourId, colours::text);
    setColour (juce::Label::outlineWhenEditingColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
    att.sendInitialUpdate();
}

void NumberField::refresh (float v)
{
    value = v;
    setText (prefix + param.getText (param.convertTo0to1 (v), 16), juce::dontSendNotification);
}

void NumberField::editorShown (juce::TextEditor* ed)
{
    // edit the bare number (without prefix / units)
    const auto& range = param.getNormalisableRange();
    const bool isHz = range.end > 100.0f;
    ed->setText (isHz ? juce::String (juce::roundToInt (value)) : juce::String (value, 1), false);
    ed->selectAll();
}

void NumberField::textWasEdited()
{
    auto t = getText().trim().replace (",", ".");
    if (t.startsWithIgnoreCase (prefix.trim())) t = t.substring (prefix.trim().length()).trim();
    if (t.isNotEmpty() && (t.containsAnyOf ("0123456789")))
    {
        const auto& range = param.getNormalisableRange();
        const float v = range.snapToLegalValue (param.convertFrom0to1 (param.getValueForText (t)));
        att.setValueAsCompleteGesture (v);
    }
    refresh (param.convertFrom0to1 (param.getValue()));
}

void NumberField::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float dir = (w.deltaY != 0.0f ? w.deltaY : w.deltaX) > 0 ? 1.0f : -1.0f;
    const auto& range = param.getNormalisableRange();
    float v = value;
    if (range.end > 100.0f) v *= std::pow (1.03f, dir);   // frequency: ~1/24 oct steps
    else                    v += 0.5f * dir;              // curve: 0.5 dB steps
    att.setValueAsCompleteGesture (juce::jlimit (range.start, range.end, v));
}

//==============================================================================
static const juce::Colour lcColour { 0xff4da3ff };
static const juce::Colour hcColour { 0xffff5fa2 };

bool SpectrumView::cutOn (int which) const
{
    return proc.apvts.getRawParameterValue (which == 0 ? "lcOn" : "hcOn")->load() > 0.5f;
}

juce::Point<float> SpectrumView::ballPos (int which) const
{
    const float f = proc.apvts.getRawParameterValue (which == 0 ? "lcFreq" : "hcFreq")->load();
    const float r = proc.apvts.getRawParameterValue (which == 0 ? "lcRes"  : "hcRes")->load();
    return { xForFreq (f), (float) getHeight() * 0.5f - r * pxPerDb() };
}

int SpectrumView::ballAt (juce::Point<float> p) const
{
    for (int w = 1; w >= 0; --w)
        if (cutOn (w) && ballPos (w).getDistanceFrom (p) < 14.0f)
            return w;
    return -1;
}

void SpectrumView::setParam (const juce::String& id, float v)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

float SpectrumView::xForFreq (float f) const
{
    return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
}

float SpectrumView::freqForX (float x) const
{
    return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, x / (float) juce::jmax (1, getWidth())));
}

int SpectrumView::notchAt (float x) const
{
    int best = -1;
    float bestDist = 9.0f;   // pixels
    for (int i = 0; i < dl::kMaxNotches; ++i)
    {
        const float f = proc.feedback.notchFreq[(size_t) i].load();
        if (f <= 0.0f) continue;
        const float d = std::abs (xForFreq (f) - x);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

void SpectrumView::mouseMove (const juce::MouseEvent& e)
{
    const int b = ballAt (e.position);
    if (b != hoverBall) { hoverBall = b; repaint(); }
    if (b >= 0) { setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor); return; }
    const int i = notchAt ((float) e.x);
    if (i != hoverIndex) { hoverIndex = i; repaint(); }
    setMouseCursor (i >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void SpectrumView::mouseExit (const juce::MouseEvent&)
{
    if (dragIndex < 0 && dragBall < 0) { hoverIndex = -1; hoverBall = -1; repaint(); }
}

void SpectrumView::mouseDown (const juce::MouseEvent& e)
{
    dragBall = ballAt (e.position);
    if (dragBall >= 0)
    {
        for (auto id : { dragBall == 0 ? "lcFreq" : "hcFreq", dragBall == 0 ? "lcRes" : "hcRes" })
            if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture();
        return;
    }
    dragIndex = notchAt ((float) e.x);
    if (dragIndex >= 0) dragFreq = proc.feedback.notchFreq[(size_t) dragIndex].load();
}

void SpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragBall >= 0)
    {
        const bool lc = dragBall == 0;
        const float f = lc ? juce::jlimit (20.0f, 1000.0f, freqForX ((float) e.x))
                           : juce::jlimit (1000.0f, 20000.0f, freqForX ((float) e.x));
        float res = ((float) getHeight() * 0.5f - (float) e.y) / pxPerDb();
        res = juce::jlimit (-12.0f, 12.0f, std::round (res * 10.0f) / 10.0f);
        if (std::abs (res) < 0.4f) res = 0.0f;   // small snap to the initial position
        setParam (lc ? "lcFreq" : "hcFreq", f);
        setParam (lc ? "lcRes"  : "hcRes",  res);
        repaint();
        return;
    }
    if (dragIndex < 0) return;
    dragFreq = juce::jlimit (25.0f, 18000.0f, freqForX ((float) e.x));
    proc.feedback.requestMove (dragIndex, dragFreq);
    repaint();
}

void SpectrumView::mouseUp (const juce::MouseEvent&)
{
    if (dragBall >= 0)
        for (auto id : { dragBall == 0 ? "lcFreq" : "hcFreq", dragBall == 0 ? "lcRes" : "hcRes" })
            if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
    dragBall = -1;
    dragIndex = -1;
}

void SpectrumView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = ballAt (e.position);
    if (b >= 0)   // reset that cut to its initial position
    {
        for (auto id : { b == 0 ? "lcFreq" : "hcFreq", b == 0 ? "lcRes" : "hcRes" })
            if (auto* prm = proc.apvts.getParameter (id))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->getDefaultValue());
                prm->endChangeGesture();
            }
        repaint();
        return;
    }
    const int i = notchAt ((float) e.x);
    if (i >= 0)
    {
        proc.feedback.requestRemove (i);
        hoverIndex = -1; dragIndex = -1;
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
    }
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

    // input spectrum (unprocessed) behind the output spectrum
    {
        juce::Path in;
        for (int i = 0; i < dl::kDisplayPoints; ++i)
        {
            const float x = (float) getWidth() * (float) i / (float) (dl::kDisplayPoints - 1);
            const float y = yForDb (proc.feedback.displayIn[(size_t) i].load());
            if (i == 0) in.startNewSubPath (x, y); else in.lineTo (x, y);
        }
        g.setColour (colours::text.withAlpha (0.38f));
        g.strokePath (in, juce::PathStrokeType (1.2f));
    }

    // output spectrum (after notches)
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

    // notches (shaded band = area covered by the notch, see "Width")
    struct NotchLabel { float x, y; juce::String text; juce::Colour colour; bool hot; };
    std::vector<NotchLabel> labels;
    int count = 0;
    const float halfBw = std::pow (2.0f, proc.feedback.getWidthOctaves() * 0.5f);
    for (int i = 0; i < dl::kMaxNotches; ++i)
    {
        float f = proc.feedback.notchFreq[(size_t) i].load();
        if (f <= 0.0f) continue;
        if (i == dragIndex) f = dragFreq;
        ++count;
        const bool manual = proc.feedback.notchManual[(size_t) i].load();
        const bool hot = (i == hoverIndex || i == dragIndex);
        const auto col = manual ? juce::Colour (0xffffd23d) : colours::orange;
        const float depth = proc.feedback.notchDepth[(size_t) i].load();
        const float x = xForFreq (f);
        const float xa = xForFreq (f / halfBw), xb = xForFreq (f * halfBw);
        const float y0 = yForDb (0.0f), y1 = yForDb (depth * 2.0f);
        g.setColour (col.withAlpha (hot ? 0.35f : 0.18f));
        g.fillRect (juce::Rectangle<float> (juce::jmin (xa, x - 2.0f), y0, juce::jmax (4.0f, xb - xa), y1 - y0));
        g.setColour (col);
        g.drawLine (x, y0, x, y1, hot ? 3.0f : 2.0f);
        juce::Path tri;
        tri.addTriangle (x - 5.0f, y1, x + 5.0f, y1, x, y1 + 7.0f);
        g.fillPath (tri);
        juce::String txt = f >= 1000.0f ? juce::String (f / 1000.0f, 2) + "k" : juce::String ((int) std::round (f));
        if (hot) txt << "  " << juce::String (depth, 1) << " dB";
        labels.push_back ({ x, y1 + 8.0f, txt, col, hot });
    }

    // ---- notch labels: never on top of each other or of the counter box
    const juce::String countText = notchesLabel + ": " + juce::String (count) + " / " + juce::String (dl::kMaxNotches);
    const juce::Font countFont (juce::FontOptions (12.5f, juce::Font::bold));
    const float countW = juce::GlyphArrangement::getStringWidth (countFont, countText) + 16.0f;
    const juce::Rectangle<float> countBox (r.getRight() - 10.0f - countW, 7.0f, countW, 20.0f);

    std::sort (labels.begin(), labels.end(), [] (const NotchLabel& a, const NotchLabel& b) { return a.x < b.x; });
    std::vector<juce::Rectangle<float>> placed { countBox };
    for (auto& lb : labels)
    {
        const juce::Font f (juce::FontOptions (lb.hot ? 12.5f : 10.5f, lb.hot ? juce::Font::bold : juce::Font::plain));
        const float w = juce::GlyphArrangement::getStringWidth (f, lb.text) + 8.0f;
        juce::Rectangle<float> box (lb.x - w * 0.5f, lb.y, w, 14.0f);
        box = box.withX (juce::jlimit (r.getX() + 2.0f, r.getRight() - w - 2.0f, box.getX()));
        for (int guard = 0; guard < 12; ++guard)
        {
            bool clash = false;
            for (auto& p : placed) if (p.intersects (box)) { clash = true; break; }
            if (! clash) break;
            box.translate (0.0f, 15.0f);
        }
        placed.push_back (box);
        if (box.getY() > lb.y + 1.0f)   // moved: thin leader line to its notch
        {
            g.setColour (lb.colour.withAlpha (0.45f));
            g.drawLine (lb.x, lb.y - 1.0f, lb.x, box.getY(), 1.0f);
        }
        g.setColour (colours::bg.withAlpha (0.8f));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (lb.colour);
        g.setFont (f);
        g.drawText (lb.text, box, juce::Justification::centred);
    }

    // ---- Low Cut / High Cut: centre line, response curve and handles
    if (cutOn (0) || cutOn (1))
    {
        const float midY = (float) getHeight() * 0.5f;
        g.setColour (colours::text.withAlpha (0.25f));
        g.drawHorizontalLine ((int) midY, 4.0f, r.getRight() - 4.0f);

        const double fs = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 48000.0;
        auto& a = proc.apvts;
        const auto lc = dl::makeCut (true,  fs, a.getRawParameterValue ("lcFreq")->load(), dl::qFromResDb (a.getRawParameterValue ("lcRes")->load()));
        const auto hc = dl::makeCut (false, fs, a.getRawParameterValue ("hcFreq")->load(), dl::qFromResDb (a.getRawParameterValue ("hcRes")->load()));
        juce::Path curve;
        for (int px = 0; px <= getWidth(); px += 2)
        {
            const double f = std::min ((double) freqForX ((float) px), fs * 0.49);
            float db = 0.0f;
            if (cutOn (0)) db += dl::magnitudeDb (lc, fs, f);
            if (cutOn (1)) db += dl::magnitudeDb (hc, fs, f);
            const float y = juce::jlimit (2.0f, (float) getHeight() - 2.0f, midY - db * pxPerDb());
            if (px == 0) curve.startNewSubPath ((float) px, y); else curve.lineTo ((float) px, y);
        }
        g.setColour (colours::text.withAlpha (0.85f));
        g.strokePath (curve, juce::PathStrokeType (2.0f));

        for (int w = 0; w < 2; ++w)
        {
            if (! cutOn (w)) continue;
            const auto c   = w == 0 ? lcColour : hcColour;
            const auto pos = ballPos (w);
            const bool hot = (w == hoverBall || w == dragBall);
            const float rad = hot ? 13.0f : 11.0f;
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (pos.x - rad - 4.0f, pos.y - rad - 4.0f, (rad + 4.0f) * 2.0f, (rad + 4.0f) * 2.0f);
            g.setColour (c);
            g.fillEllipse (pos.x - rad, pos.y - rad, rad * 2.0f, rad * 2.0f);
            g.setColour (colours::bg);
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawText (w == 0 ? "LC" : "HC", juce::Rectangle<float> (pos.x - rad, pos.y - rad, rad * 2.0f, rad * 2.0f),
                        juce::Justification::centred);
            if (hot)
            {
                auto* fp = a.getParameter (w == 0 ? "lcFreq" : "hcFreq");
                auto* rp = a.getParameter (w == 0 ? "lcRes"  : "hcRes");
                const auto txt = fp->getCurrentValueAsText() + "  ·  Q " + rp->getCurrentValueAsText() + " dB";
                g.setColour (c);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText (txt, juce::Rectangle<float> (pos.x - 90.0f, pos.y - rad - 22.0f, 180.0f, 16.0f), juce::Justification::centred);
            }
        }
    }

    g.setColour (colours::dim.withAlpha (0.8f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (hintText, getLocalBounds().reduced (12, 8).withTrimmedBottom (14), juce::Justification::bottomRight);

    g.setColour (colours::bg.withAlpha (0.85f));
    g.fillRoundedRectangle (countBox, 4.0f);
    g.setColour (colours::text.withAlpha (0.9f));
    g.setFont (countFont);
    g.drawText (countText, countBox, juce::Justification::centred);

    // legend: input / output
    {
        auto lg = juce::Rectangle<float> (46.0f, 9.0f, 300.0f, 14.0f);
        g.setFont (juce::FontOptions (11.0f));
        g.setColour (colours::text.withAlpha (0.45f));
        g.fillRect (lg.getX(), lg.getCentreY() - 1.0f, 14.0f, 2.0f);
        const float w1 = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (11.0f)), legendIn);
        g.drawText (legendIn, lg.withTrimmedLeft (18.0f), juce::Justification::centredLeft);
        const float x2 = lg.getX() + 18.0f + w1 + 14.0f;
        g.setColour (colours::teal);
        g.fillRect (x2, lg.getCentreY() - 1.0f, 14.0f, 2.0f);
        g.drawText (legendOut, juce::Rectangle<float> (x2 + 18.0f, lg.getY(), 220.0f, lg.getHeight()), juce::Justification::centredLeft);
    }

    // routing warning
    if (proc.feedback.routingWarning.load())
    {
        const float f = proc.feedback.routingFreq.load();
        const juce::String fs = f >= 1000.0f ? juce::String (f / 1000.0f, 2) + " kHz" : juce::String ((int) std::round (f)) + " Hz";
        auto box = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 40.0f, 620.0f), 50.0f).withY (r.getY() + 34.0f);
        g.setColour (colours::red.withAlpha (0.92f));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText ("! " + routing1 + " (" + fs + ")", box.removeFromTop (25.0f).withTrimmedTop (4.0f).reduced (10.0f, 0.0f), juce::Justification::centred);
        g.setFont (juce::FontOptions (11.5f));
        g.drawFittedText (routing2, box.reduced (10.0f, 2.0f).toNearestInt(), juce::Justification::centredTop, 1);
    }

    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
}

//==============================================================================
void Meter::set (float db, bool isReduction)
{
    if (! initialised || reduction != isReduction) { hold = db; holdFrames = 0; initialised = true; }
    level = db; reduction = isReduction;
    // numeric readout: peak value held for ~0.5 s so it can be read
    const bool worse = reduction ? db < hold : db > hold;
    if (worse || ++holdFrames > 15) { hold = db; holdFrames = 0; }
    shown = hold;
    repaint();
}

void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto cap = r.removeFromBottom (16.0f);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (caption, cap, juce::Justification::centred);

    // numeric value in dB
    auto valueArea = r.removeFromTop (18.0f);
    juce::String txt;
    if (reduction)          txt = juce::String (shown, 1);
    else if (shown <= -99.0f) txt = "-inf";
    else                    txt = juce::String (shown, 1);
    g.setColour (! reduction && shown > -0.5f ? colours::red : colours::text);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (txt, valueArea, juce::Justification::centred);

    // bar on the left, dB scale on the right
    auto scaleArea = r.removeFromRight (18.0f);
    r = r.reduced (2.0f, 2.0f);
    scaleArea = scaleArea.withTrimmedTop (2.0f).withTrimmedBottom (2.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 3.0f);

    const float range = reduction ? 30.0f : 60.0f;
    const auto yFor = [&] (float db)
    {
        return reduction ? r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, -db / range)
                         : r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, (db + range) / range);
    };

    if (reduction)
    {
        g.setColour (colours::violet);
        g.fillRoundedRectangle (r.withBottom (yFor (level)), 3.0f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (colours::red, r.getX(), r.getY(),
                                                 colours::green, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r.withTop (yFor (level)), 3.0f);
    }

    g.setFont (juce::FontOptions (9.0f));
    const float ticksIn[]  = { 0.0f, -6.0f, -12.0f, -24.0f, -36.0f, -48.0f, -60.0f };
    const float ticksGr[]  = { 0.0f, -3.0f, -6.0f, -12.0f, -18.0f, -24.0f, -30.0f };
    for (float t : (reduction ? ticksGr : ticksIn))
    {
        const float y = yFor (t);
        g.setColour (colours::bg.withAlpha (0.6f));
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
        g.setColour (colours::dim);
        g.drawText (juce::String ((int) -std::abs (t)), juce::Rectangle<float> (scaleArea.getX(), y - 5.0f, scaleArea.getWidth(), 10.0f),
                    juce::Justification::centredLeft);
    }

    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

//==============================================================================
DeLarsenEditor::DeLarsenEditor (DeLarsenProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      feedbackKnob (p.apvts, "feedback",    colours::orange, " %"),
      sensKnob     (p.apvts, "sensitivity", colours::orange.withRotatedHue (0.05f), " %"),
      widthKnob    (p.apvts, "width",       juce::Colour (0xffffd23d), ""),
      cleanKnob    (p.apvts, "clean",       colours::teal,   " %"),
      dereverbKnob (p.apvts, "dereverb",    colours::violet, " %"),
      outputKnob   (p.apvts, "output",      colours::text.darker (0.25f), " dB"),
      spectrum (p),
      bypassAtt (p.apvts, "bypass", bypassButton),
      holdAtt   (p.apvts, "hold",   holdButton)
{
    setLookAndFeel (&lnf);

    for (auto* k : { &feedbackKnob, &sensKnob, &widthKnob, &cleanKnob, &dereverbKnob, &outputKnob })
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

    // ---- Low Cut / High Cut controls
    auto& ap = proc.apvts;
    lcButton.setButtonText ("Low Cut");
    hcButton.setButtonText ("High Cut");
    lcButton.setColour (juce::ToggleButton::tickColourId, lcColour);
    hcButton.setColour (juce::ToggleButton::tickColourId, hcColour);
    lcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, "lcOn", lcButton);
    hcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, "hcOn", hcButton);
    lcFreqField = std::make_unique<NumberField> (*ap.getParameter ("lcFreq"), lcColour);
    lcResField  = std::make_unique<NumberField> (*ap.getParameter ("lcRes"),  lcColour, "Q ");
    hcFreqField = std::make_unique<NumberField> (*ap.getParameter ("hcFreq"), hcColour);
    hcResField  = std::make_unique<NumberField> (*ap.getParameter ("hcRes"),  hcColour, "Q ");
    for (juce::Component* c : { (juce::Component*) &lcButton, (juce::Component*) &hcButton,
                                (juce::Component*) lcFreqField.get(), (juce::Component*) lcResField.get(),
                                (juce::Component*) hcFreqField.get(), (juce::Component*) hcResField.get() })
        addAndMakeVisible (c);

    // ---- presets
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < 100) proc.loadFactoryPreset (id - 1);
        else if (juce::isPositiveAndBelow (id - 100, userPresetFiles.size()))
            proc.loadPresetFile (userPresetFiles[id - 100]);
        shownPreset = proc.getPresetName();
    };
    importButton.onClick = [this] { importPreset(); };
    saveButton.onClick   = [this] { savePreset(); };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (importButton);
    addAndMakeVisible (saveButton);

    applyLanguage();
    setResizable (true, true);
    setResizeLimits (960, 560, 1800, 1100);
    setSize (1040, 620);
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
    widthKnob.setText    (L::tr (l, "width"),       L::tr (l, "tipWidth"));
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
    spectrum.hintText = L::tr (l, "hint");
    spectrum.legendIn  = L::tr (l, "legendIn");
    spectrum.legendOut = L::tr (l, "legendOut");
    spectrum.routing1  = L::tr (l, "routing1");
    spectrum.routing2  = L::tr (l, "routing2");
    lcButton.setTooltip (L::tr (l, "tipLc"));
    hcButton.setTooltip (L::tr (l, "tipHc"));
    lcFreqField->setTooltip (L::tr (l, "tipFreq"));
    hcFreqField->setTooltip (L::tr (l, "tipFreq"));
    lcResField->setTooltip (L::tr (l, "tipQ"));
    hcResField->setTooltip (L::tr (l, "tipQ"));
    importButton.setButtonText (L::tr (l, "import"));
    saveButton.setButtonText (L::tr (l, "save"));
    presetBox.setTooltip (L::tr (l, "tipPresets"));
    presetBox.setTextWhenNothingSelected (L::tr (l, "choosePreset"));
    refreshPresetList();
    inMeter.caption  = L::tr (l, "in");
    grMeter.caption  = L::tr (l, "gr");
    outMeter.caption = L::tr (l, "out");
    lastEventCounter = -1;   // refresh status text
    repaint();
}

void DeLarsenEditor::refreshPresetList()
{
    const int l = proc.getLanguage();
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading (L::tr (l, "factory"));
    for (int i = 0; i < (int) dl::presets::factory().size(); ++i)
        presetBox.addItem (dl::presets::factoryName (i, l), i + 1);

    userPresetFiles = dl::presets::userFiles();
    if (! userPresetFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading (L::tr (l, "userPresets"));
        for (int i = 0; i < userPresetFiles.size(); ++i)
            presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), 100 + i);
    }

    shownPreset = proc.getPresetName();
    if (shownPreset.startsWith ("factory:"))
        presetBox.setSelectedId (shownPreset.fromFirstOccurrenceOf (":", false, false).getIntValue() + 1, juce::dontSendNotification);
    else
        for (int i = 0; i < userPresetFiles.size(); ++i)
            if (userPresetFiles[i].getFileNameWithoutExtension() == shownPreset)
                presetBox.setSelectedId (100 + i, juce::dontSendNotification);
}

void DeLarsenEditor::importPreset()
{
    const int l = proc.getLanguage();
    chooser = std::make_unique<juce::FileChooser> (L::tr (l, "importTitle"),
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*.dlpreset;*.xml");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, l] (const juce::FileChooser& fc)
        {
            const auto src = fc.getResult();
            if (! src.existsAsFile()) return;
            const auto dir = dl::presets::folder();
            auto dest = dir.getChildFile (src.getFileNameWithoutExtension() + ".dlpreset");
            if (src.getParentDirectory() != dir || src.getFileExtension() != ".dlpreset")
            {
                if (dest.existsAsFile() && dest != src) dest = dest.getNonexistentSibling();
                src.copyFileTo (dest);
            }
            else dest = src;

            if (! proc.loadPresetFile (dest))
            {
                if (dest != src) dest.deleteFile();
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "DeLarsen", L::tr (l, "invalidPreset"));
            }
            refreshPresetList();
        });
}

void DeLarsenEditor::savePreset()
{
    const int l = proc.getLanguage();
    juce::String name = proc.getPresetName();
    if (name.isEmpty() || name.startsWith ("factory:")) name = "Preset";
    chooser = std::make_unique<juce::FileChooser> (L::tr (l, "saveTitle"),
                                                   dl::presets::folder().getChildFile (name + ".dlpreset"), "*.dlpreset");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                            | juce::FileBrowserComponent::warnAboutOverwriting,
        [this, l] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (f.getFileExtension() != ".dlpreset") f = f.withFileExtension ("dlpreset");
            if (! proc.savePresetFile (f))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "DeLarsen", L::tr (l, "saveFailed"));
            refreshPresetList();
        });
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

    lcFreqField->setDimmed (! lcButton.getToggleState());
    lcResField->setDimmed (! lcButton.getToggleState());
    hcFreqField->setDimmed (! hcButton.getToggleState());
    hcResField->setDimmed (! hcButton.getToggleState());
    if (proc.getPresetName() != shownPreset) refreshPresetList();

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
    // tagline on the first line, author credit on the second
    auto textArea = header.withTrimmedRight (320).withTrimmedLeft (6);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (L::tr (proc.getLanguage(), "tagline"), textArea.removeFromTop (textArea.getHeight() / 2),
                juce::Justification::bottomLeft);
    g.setColour (colours::orange.interpolatedWith (colours::text, 0.5f));
    g.setFont (juce::FontOptions (12.5f, juce::Font::italic));
    g.drawText (L::tr (proc.getLanguage(), "createdBy"), textArea.withTrimmedTop (2), juce::Justification::topLeft);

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

    r = r.reduced (20, 10);

    // row above the graph: Low Cut | presets | High Cut
    auto cutRow = r.removeFromTop (30);
    r.removeFromTop (8);
    lcButton.setBounds (cutRow.removeFromLeft (108));
    cutRow.removeFromLeft (6);
    lcFreqField->setBounds (cutRow.removeFromLeft (80).reduced (0, 2));
    cutRow.removeFromLeft (6);
    lcResField->setBounds (cutRow.removeFromLeft (90).reduced (0, 2));
    hcResField->setBounds (cutRow.removeFromRight (90).reduced (0, 2));
    cutRow.removeFromRight (6);
    hcFreqField->setBounds (cutRow.removeFromRight (80).reduced (0, 2));
    cutRow.removeFromRight (6);
    hcButton.setBounds (cutRow.removeFromRight (108));
    {
        auto mid = cutRow.withSizeKeepingCentre (juce::jmin (cutRow.getWidth() - 20, 430), cutRow.getHeight());
        saveButton.setBounds (mid.removeFromRight (86));
        mid.removeFromRight (6);
        importButton.setBounds (mid.removeFromRight (86));
        mid.removeFromRight (6);
        presetBox.setBounds (mid);
    }

    auto knobs = r.removeFromBottom (170);
    r.removeFromBottom (8);
    auto controls = r.removeFromBottom (34);
    r.removeFromBottom (10);

    auto meters = r.removeFromRight (150);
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

    const int kw = knobs.getWidth() / 6;
    for (auto* k : { &feedbackKnob, &sensKnob, &widthKnob, &cleanKnob, &dereverbKnob, &outputKnob })
        k->setBounds (knobs.removeFromLeft (kw).reduced (6, 0));
}
