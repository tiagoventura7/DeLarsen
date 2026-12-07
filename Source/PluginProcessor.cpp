#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout DeLarsenProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    const auto pct = juce::AudioParameterFloatAttributes().withLabel ("%");

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "feedback", 1 }, "Anti-Feedback",
                    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 70.0f, pct));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "sensitivity", 1 }, "Sensitivity",
                    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
    {
        juce::NormalisableRange<float> range (dl::FeedbackSuppressor::kMinWidthOct, dl::FeedbackSuppressor::kMaxWidthOct);
        range.setSkewForCentre (0.1f);
        auto attr = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return "1/" + juce::String (juce::roundToInt (1.0f / v)) + " oct"; })
            .withValueFromStringFunction ([] (const juce::String& t)
            {
                auto txt = t.trim();
                if (txt.startsWith ("1/")) return 1.0f / juce::jmax (1.0f, txt.substring (2).getFloatValue());
                return txt.getFloatValue();
            });
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "width", 1 }, "Notch width",
                        range, 0.1f, attr));
    }
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "clean", 1 }, "Clean",
                    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "dereverb", 1 }, "De-Reverb",
                    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f, pct));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "output", 1 }, "Output",
                    juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    juce::AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode",
                    juce::StringArray { "Live", "Quality" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hold", 1 }, "Hold notches", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return { p.begin(), p.end() };
}

DeLarsenProcessor::DeLarsenProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DeLarsen", createLayout())
{
    pFeedback = apvts.getRawParameterValue ("feedback");
    pSens     = apvts.getRawParameterValue ("sensitivity");
    pWidth    = apvts.getRawParameterValue ("width");
    pClean    = apvts.getRawParameterValue ("clean");
    pDerev    = apvts.getRawParameterValue ("dereverb");
    pOutput   = apvts.getRawParameterValue ("output");
    pMode     = apvts.getRawParameterValue ("mode");
    pHold     = apvts.getRawParameterValue ("hold");
    pBypass   = apvts.getRawParameterValue ("bypass");
    bypassParam = apvts.getParameter ("bypass");

    int lang = dl::lang::systemDefault();
    if (auto s = openSettings())
        lang = s->getIntValue ("language", lang);
    apvts.state.setProperty ("lang", lang, nullptr);
}

std::unique_ptr<juce::PropertiesFile> DeLarsenProcessor::openSettings() const
{
    juce::PropertiesFile::Options o;
    o.applicationName     = "DeLarsen";
    o.filenameSuffix      = "settings";
    o.folderName          = "DeLarsen";
    o.osxLibrarySubFolder = "Application Support";
    return std::make_unique<juce::PropertiesFile> (o);
}

int DeLarsenProcessor::getLanguage() const
{
    return (int) apvts.state.getProperty ("lang", dl::lang::EN);
}

void DeLarsenProcessor::setLanguage (int lang)
{
    apvts.state.setProperty ("lang", lang, nullptr);
    if (auto s = openSettings())
    {
        s->setValue ("language", lang);
        s->saveIfNeeded();
    }
}

bool DeLarsenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void DeLarsenProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int ch = juce::jmax (1, getTotalNumOutputChannels());
    feedback.prepare (sampleRate, ch);
    liveCleaner.prepare (sampleRate, samplesPerBlock, ch);
    spectralCleaner.prepare (sampleRate, ch);

    outGain.reset (sampleRate, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    activeMode = (int) pMode->load();
    currentMode.store (activeMode);
    setLatencySamples (activeMode == 1 ? spectralCleaner.getLatency() : 0);
}

static float peakDb (const juce::AudioBuffer<float>& b, int numCh)
{
    float m = 0.0f;
    for (int ch = 0; ch < numCh; ++ch)
        m = std::max (m, b.getMagnitude (ch, 0, b.getNumSamples()));
    return juce::Decibels::gainToDecibels (m, -100.0f);
}

void DeLarsenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int numCh = juce::jmin (numIn, numOut);
    if (numCh == 0 || buffer.getNumSamples() == 0) return;

    const bool bypass = pBypass->load() > 0.5f;
    const int  mode   = (int) pMode->load();
    if (mode != activeMode)
    {
        activeMode = mode;
        currentMode.store (mode);
        liveCleaner.reset();
        spectralCleaner.reset();
        setLatencySamples (mode == 1 ? spectralCleaner.getLatency() : 0);
    }

    const float in = peakDb (buffer, numCh);
    inLevelDb.store (std::max (in, inLevelDb.load() - 3.0f));

    const float fb    = pFeedback->load() * 0.01f;
    const float clean = bypass ? 0.0f : pClean->load() * 0.01f;
    const float derev = bypass ? 0.0f : pDerev->load() * 0.01f;

    feedback.setParameters (fb, pSens->load() * 0.01f, pHold->load() > 0.5f, pWidth->load());
    feedback.process (buffer, ! bypass);

    if (mode == 1)
        spectralCleaner.process (buffer, clean, derev);   // still runs in bypass to keep latency aligned
    else if (! bypass)
        liveCleaner.process (buffer, clean, derev);

    outGain.setTargetValue (bypass ? 1.0f : juce::Decibels::decibelsToGain (pOutput->load()));
    if (outGain.isSmoothing())
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float g = outGain.getNextValue();
            for (int ch = 0; ch < numCh; ++ch) buffer.getWritePointer (ch)[i] *= g;
        }
    }
    else if (std::abs (outGain.getTargetValue() - 1.0f) > 1.0e-6f)
    {
        buffer.applyGain (0, buffer.getNumSamples(), outGain.getTargetValue());
    }

    const float out = peakDb (buffer, numCh);
    outLevelDb.store (std::max (out, outLevelDb.load() - 3.0f));
}

void DeLarsenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DeLarsenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            const int lang = getLanguage();
            auto tree = juce::ValueTree::fromXml (*xml);
            if (! tree.hasProperty ("lang")) tree.setProperty ("lang", lang, nullptr);
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* DeLarsenProcessor::createEditor()
{
    return new DeLarsenEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DeLarsenProcessor();
}
