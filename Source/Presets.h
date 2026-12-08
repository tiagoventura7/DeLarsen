#pragma once
// DeLarsen presets: built-in ("factory") presets plus user presets stored as
// .dlpreset files (XML) in  Documents/DeLarsen/Presets
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "dev"
#endif

namespace dl::presets
{
struct Factory
{
    const char* pt;
    const char* en;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Factory>& factory()
{
    static const std::vector<Factory> list {
        { "Padrão", "Default", {} },
        { "Voz em palco", "Stage vocal",
          { { "feedback", 80 }, { "sensitivity", 60 }, { "width", 0.1f }, { "clean", 25 }, { "dereverb", 10 },
            { "lcOn", 1 }, { "lcFreq", 120 }, { "lcRes", 0 } } },
        { "Palestra / conferência", "Speech / conference",
          { { "feedback", 85 }, { "sensitivity", 65 }, { "width", 1.0f / 12.0f }, { "clean", 45 }, { "dereverb", 25 },
            { "lcOn", 1 }, { "lcFreq", 100 }, { "hcOn", 1 }, { "hcFreq", 12000 } } },
        { "Microfone de lapela", "Lavalier microphone",
          { { "feedback", 90 }, { "sensitivity", 70 }, { "width", 1.0f / 16.0f }, { "clean", 40 }, { "dereverb", 20 },
            { "lcOn", 1 }, { "lcFreq", 150 }, { "hcOn", 1 }, { "hcFreq", 12000 } } },
        { "Sala reverberante", "Reverberant room",
          { { "feedback", 75 }, { "sensitivity", 55 }, { "clean", 30 }, { "dereverb", 50 },
            { "lcOn", 1 }, { "lcFreq", 100 } } },
        { "Igreja", "Church",
          { { "feedback", 80 }, { "sensitivity", 60 }, { "clean", 35 }, { "dereverb", 60 }, { "mode", 1 },
            { "lcOn", 1 }, { "lcFreq", 120 }, { "hcOn", 1 }, { "hcFreq", 10000 } } },
        { "Música ao vivo (suave)", "Live music (gentle)",
          { { "feedback", 60 }, { "sensitivity", 35 }, { "width", 1.0f / 16.0f }, { "clean", 10 }, { "dereverb", 0 } } },
        { "Tocar a sala (soundcheck)", "Ring out the room (soundcheck)",
          { { "feedback", 100 }, { "sensitivity", 80 }, { "hold", 1 }, { "clean", 0 }, { "dereverb", 0 } } },
    };
    return list;
}

inline juce::String factoryName (int index, int language)
{
    const auto& f = factory()[(size_t) index];
    return juce::String::fromUTF8 (language == 0 ? f.pt : f.en);
}

inline juce::File folder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("DeLarsen").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

inline juce::Array<juce::File> userFiles()
{
    auto files = folder().findChildFiles (juce::File::findFiles, false, "*.dlpreset");
    files.sort();
    return files;
}

inline bool isPresetParameter (const juce::String& id) { return id != "bypass"; }

inline void setParam (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

/** Factory presets start from the default of every parameter, then apply their own values. */
inline void applyFactory (juce::AudioProcessorValueTreeState& apvts, int index)
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isPresetParameter (rp->getParameterID()))
            {
                rp->beginChangeGesture();
                rp->setValueNotifyingHost (rp->getDefaultValue());
                rp->endChangeGesture();
            }
    for (auto& [id, v] : factory()[(size_t) index].values)
        setParam (apvts, id, v);
}

inline bool save (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    juce::XmlElement xml ("DeLarsenPreset");
    xml.setAttribute ("name", file.getFileNameWithoutExtension());
    xml.setAttribute ("version", JucePlugin_VersionString);
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isPresetParameter (rp->getParameterID()))
            {
                auto* e = xml.createNewChildElement ("PARAM");
                e->setAttribute ("id", rp->getParameterID());
                e->setAttribute ("value", (double) rp->convertFrom0to1 (rp->getValue()));
            }
    return xml.writeTo (file);
}

inline bool load (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("DeLarsenPreset")) return false;
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
    {
        const auto id = e->getStringAttribute ("id");
        if (isPresetParameter (id))
            setParam (apvts, id, (float) e->getDoubleAttribute ("value"));
    }
    return true;
}
} // namespace dl::presets
