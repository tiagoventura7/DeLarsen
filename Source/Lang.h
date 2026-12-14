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
        { "legendIn",     { "Entrada", "Input" } },
        { "legendOut",    { "Saída (após notches)", "Output (after notches)" } },
        { "routing1",     { "O feedback continua na ENTRADA, mas não sai pelo DeLarsen", "Feedback persists at the INPUT but is not coming out of DeLarsen" } },
        { "routing2",     { "Verifique se o microfone também chega à PA por outro caminho (mesa/routing) ou se as colunas recebem a saída do DeLarsen.",
                            "Check whether the microphone also reaches the PA another way (mixer/routing) and that the speakers get DeLarsen's output." } },
        { "lowCut",       { "Low Cut", "Low Cut" } },
        { "highCut",      { "High Cut", "High Cut" } },
        { "presets",      { "Presets", "Presets" } },
        { "import",       { "Importar", "Import" } },
        { "save",         { "Guardar", "Save" } },
        { "factory",      { "Fábrica", "Factory" } },
        { "userPresets",  { "Utilizador", "User" } },
        { "choosePreset", { "Escolher preset…", "Choose preset…" } },
        { "importTitle",  { "Importar preset", "Import preset" } },
        { "saveTitle",    { "Guardar preset", "Save preset" } },
        { "invalidPreset",{ "O ficheiro escolhido não é um preset válido do DeLarsen.", "The selected file is not a valid DeLarsen preset." } },
        { "saveFailed",   { "Não foi possível guardar o preset.", "Could not save the preset." } },
        { "tipLc",        { "Filtro passa-alto (12 dB/oit). No gráfico: arraste a bola LC na horizontal para a frequência e na vertical para a curva (Q); duplo clique repõe.",
                            "High-pass filter (12 dB/oct). In the graph: drag the LC ball sideways for frequency and up/down for the curve (Q); double-click resets." } },
        { "tipHc",        { "Filtro passa-baixo (12 dB/oit). No gráfico: arraste a bola HC na horizontal para a frequência e na vertical para a curva (Q); duplo clique repõe.",
                            "Low-pass filter (12 dB/oct). In the graph: drag the HC ball sideways for frequency and up/down for the curve (Q); double-click resets." } },
        { "tipFreq",      { "Frequência de corte. Clique para escrever (ex.: 120 ou 8k); roda do rato para ajustar.",
                            "Cut-off frequency. Click to type (e.g. 120 or 8k); mouse wheel to adjust." } },
        { "tipQ",         { "Curva (Q) em dB: 0 = posição inicial (Butterworth), positivo = ressonância no corte, negativo = curva mais suave. Clique para escrever.",
                            "Curve (Q) in dB: 0 = initial position (Butterworth), positive = resonance at the cut-off, negative = softer knee. Click to type." } },
        { "tipPresets",   { "Presets de fábrica e do utilizador (Documentos/DeLarsen/Presets).",
                            "Factory and user presets (Documents/DeLarsen/Presets)." } },
        { "createdBy",    { "Criado por: Tiago Ventura", "Created by: Tiago Ventura" } },
        { "hint",         { "Notch: arraste para mover · duplo clique remove   |   LC/HC: horizontal = frequência · vertical = curva",
                            "Notch: drag to move · double-click removes   |   LC/HC: sideways = frequency · up/down = curve" } },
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
