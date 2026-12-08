#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/FeedbackSuppressor.h"
#include "DSP/LiveCleaner.h"
#include "DSP/SpectralCleaner.h"
#include "DSP/CutFilters.h"
#include "Lang.h"

class DeLarsenProcessor : public juce::AudioProcessor
{
public:
    DeLarsenProcessor();
    ~DeLarsenProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DeLarsen"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    // ---- language
    int  getLanguage() const;
    void setLanguage (int lang);

    // ---- shared with the editor
    juce::AudioProcessorValueTreeState apvts;
    dl::FeedbackSuppressor feedback;
    dl::LiveCleaner        liveCleaner;
    dl::SpectralCleaner    spectralCleaner;
    dl::CutFilters         cutFilters;

    // ---- presets (message thread)
    void   loadFactoryPreset (int index);
    bool   loadPresetFile (const juce::File& f);
    bool   savePresetFile (const juce::File& f);
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "").toString(); }
    std::atomic<float> inLevelDb  { -100.0f };
    std::atomic<float> outLevelDb { -100.0f };
    std::atomic<int>   currentMode { 0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    std::unique_ptr<juce::PropertiesFile> openSettings() const;

    std::atomic<float>* pFeedback = nullptr;
    std::atomic<float>* pSens     = nullptr;
    std::atomic<float>* pWidth    = nullptr;
    std::atomic<float>* pLcOn = nullptr, *pLcFreq = nullptr, *pLcRes = nullptr;
    std::atomic<float>* pHcOn = nullptr, *pHcFreq = nullptr, *pHcRes = nullptr;
    std::atomic<float>* pClean    = nullptr;
    std::atomic<float>* pDerev    = nullptr;
    std::atomic<float>* pOutput   = nullptr;
    std::atomic<float>* pMode     = nullptr;
    std::atomic<float>* pHold     = nullptr;
    std::atomic<float>* pBypass   = nullptr;
    juce::AudioProcessorParameter* bypassParam = nullptr;

    juce::SmoothedValue<float> outGain;
    int activeMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeLarsenProcessor)
};
