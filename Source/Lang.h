#pragma once
// Interface texts: Português (0) / English (1)
#include <juce_core/juce_core.h>
#include <map>

namespace dl::lang
{
enum Language { PT = 0, EN = 1 };

struct Pair { const char* pt; const char* en; };

inline const std::map<juce::String, Pair>& table()
{
    static const std::map<juce::String, Pair> t {
        { "tagline",      { "Supressor de feedback e limpeza para som ao vivo", "Live feedback suppressor & cleaner" } },
        { "language",     { "Idioma", "Language" } },
        { "feedback",     { "Anti-Feedback", "Anti-Feedback" } },
        { "sensitivity",  { "Sensibilidade", "Sensitivity" } },
        { "width",        { "Abrangência", "Width" } },
        { "clean",        { "Limpeza", "Clean" } },
        { "createdBy",    { "Criado por: Tiago Ventura", "Created by: Tiago Ventura" } },
        { "hint",         { "Arraste um notch para o mover · duplo clique para o remover",
                            "Drag a notch to move it · double-click to remove it" } },
        { "manual",       { "manual", "manual" } },
        { "dereverb",     { "Dereverb", "De-Reverb" } },
        { "output",       { "Saída", "Output" } },
        { "modeLive",     { "Live · 0 ms", "Live · 0 ms" } },
        { "modeQuality",  { "Qualidade", "Quality" } },
        { "hold",         { "Fixar notches", "Hold notches" } },
        { "reset",        { "Limpar notches", "Clear notches" } },
        { "bypass",       { "Bypass", "Bypass" } },
        { "notches",      { "Notches ativos", "Active notches" } },
        { "latency",      { "Latência", "Latency" } },
        { "listening",    { "A escutar…", "Listening…" } },
        { "suppressed",   { "Feedback suprimido em", "Feedback suppressed at" } },
        { "bypassed",     { "Em bypass", "Bypassed" } },
        { "in",           { "ENT", "IN" } },
        { "out",          { "SAÍ", "OUT" } },
        { "gr",           { "RED", "GR" } },
        { "tipFeedback",  { "Profundidade máxima dos filtros anti-feedback (0 = desligado).",
                            "Maximum depth of the anti-feedback filters (0 = off)." } },
        { "tipSens",      { "Rapidez/agressividade da deteção. Valores altos reagem antes, mas podem marcar notas musicais.",
                            "Detection speed/aggressiveness. High values react sooner but may catch musical notes." } },
        { "tipWidth",     { "Largura de cada notch e área à sua volta onde uma nova deteção aprofunda esse notch em vez de criar outro. Reduza quando houver feedback perto de notches existentes.",
                            "Width of each notch and the area around it where a new detection deepens that notch instead of creating another. Lower it when feedback appears close to existing notches." } },
        { "tipClean",     { "Reduz ruído de fundo e bleed de outras fontes.",
                            "Reduces background noise and bleed from other sources." } },
        { "tipDereverb",  { "Encurta a reverberação da sala.", "Shortens room reverberation." } },
        { "tipOutput",    { "Ganho de saída.", "Output gain." } },
        { "tipLive",      { "Latência zero: filtros IIR e expansor multibanda.", "Zero latency: IIR filters and multiband expander." } },
        { "tipQuality",   { "Limpeza espectral de maior qualidade (+21 ms de latência a 48 kHz).",
                            "Higher quality spectral cleanup (+21 ms latency at 48 kHz)." } },
        { "tipHold",      { "Mantém os notches colocados (ideal depois de 'tocar a sala').",
                            "Keeps placed notches (ideal after ringing out the room)." } },
        { "tipReset",     { "Remove todos os notches.", "Removes all notches." } },
    };
    return t;
}

inline juce::String tr (int language, const juce::String& key)
{
    const auto& t = table();
    auto it = t.find (key);
    if (it == t.end()) return key;
    return juce::String::fromUTF8 (language == PT ? it->second.pt : it->second.en);
}

inline int systemDefault()
{
    return juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("pt") ? PT : EN;
}
} // namespace dl::lang
