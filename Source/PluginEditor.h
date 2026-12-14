#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace dl::ui
{
namespace colours
{
    const juce::Colour bg        { 0xff101216 };
    const juce::Colour panel     { 0xff181b21 };
    const juce::Colour panelEdge { 0xff2a2f38 };
    const juce::Colour text      { 0xffe8eaee };
    const juce::Colour dim       { 0xff8a919c };
    const juce::Colour orange    { 0xffff8a3d };
    const juce::Colour teal      { 0xff39d0c0 };
    const juce::Colour violet    { 0xffa98bff };
    const juce::Colour red       { 0xffff4d5e };
    const juce::Colour green     { 0xff59d97a };
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, juce::Colour c, const juce::String& suffix);
    void setText (const juce::String& name, const juce::String& tip);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment att;
};

/** Numeric field bound to a parameter: click to type a value, mouse wheel to nudge. */
class NumberField : public juce::Label
{
public:
    NumberField (juce::RangedAudioParameter& p, juce::Colour accent, juce::String prefix = {});
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void setDimmed (bool d) { setAlpha (d ? 0.45f : 1.0f); }
protected:
    void textWasEdited() override;
    void editorShown (juce::TextEditor*) override;
private:
    void refresh (float v);
    juce::RangedAudioParameter& param;
    juce::String prefix;
    float value = 0.0f;
    juce::ParameterAttachment att;
};

class SpectrumView : public juce::Component
{
public:
    explicit SpectrumView (DeLarsenProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String notchesLabel, hintText, legendIn, legendOut, routing1, routing2;
private:
    float xForFreq (float f) const;
    float freqForX (float x) const;
    float yForDb (float db) const;
    int   notchAt (float x) const;
    DeLarsenProcessor& proc;
    int hoverIndex = -1, dragIndex = -1;
    float dragFreq = 0.0f;

    // Low Cut (0) / High Cut (1) handles
    int  ballAt (juce::Point<float> p) const;
    juce::Point<float> ballPos (int which) const;
    bool cutOn (int which) const;
    float pxPerDb() const { return (float) getHeight() * 0.38f / 12.0f; }
    void setParam (const juce::String& id, float v);
    int hoverBall = -1, dragBall = -1;
};

class Meter : public juce::Component
{
public:
    void set (float db, bool isReduction);
    void paint (juce::Graphics&) override;
    juce::String caption;
private:
    float level = -100.0f, shown = -100.0f, hold = -100.0f;
    int holdFrames = 0;
    bool reduction = false, initialised = false;
};
} // namespace dl::ui

class DeLarsenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DeLarsenEditor (DeLarsenProcessor&);
    ~DeLarsenEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyLanguage();
    void setMode (int m);

    DeLarsenProcessor& proc;
    dl::ui::LookAndFeel lnf;

    juce::ComboBox languageBox;
    juce::Label    languageLabel;
    juce::ToggleButton bypassButton, holdButton;
    juce::TextButton resetButton, liveButton, qualityButton;
    juce::Label statusLabel, latencyLabel;

    void refreshPresetList();
    void importPreset();
    void savePreset();

    juce::ToggleButton lcButton, hcButton;
    std::unique_ptr<dl::ui::NumberField> lcFreqField, lcResField, hcFreqField, hcResField;
    juce::ComboBox presetBox;
    juce::TextButton importButton, saveButton;
    juce::Array<juce::File> userPresetFiles;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lcAtt, hcAtt;
    juce::String shownPreset;

    dl::ui::Knob feedbackKnob, sensKnob, widthKnob, cleanKnob, dereverbKnob, outputKnob;
    dl::ui::SpectrumView spectrum;
    dl::ui::Meter inMeter, grMeter, outMeter;

    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAtt, holdAtt;
    juce::TooltipWindow tooltips { this, 600 };

    int lastEventCounter = 0;
    double lastEventTime = -100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeLarsenEditor)
};
