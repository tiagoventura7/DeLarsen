# DeLarsen

**PT** · Supressor de feedback (efeito Larsen) e limpeza de som para áudio ao vivo — VST3 / AU / LV2 e aplicação standalone para Windows, macOS e Linux. Interface em Português e Inglês.

**EN** · Live feedback (Larsen) suppressor and cleaner — VST3 / AU / LV2 plugin and standalone app for Windows, macOS and Linux. Portuguese and English interface.

![DeLarsen](docs/screenshot-pt.png)

---

## Português

### O que faz
| Controlo | Função |
|---|---|
| **Anti-Feedback** | Profundidade máxima dos filtros anti-feedback (0 = desligado, 100 % = até −36 dB). |
| **Sensibilidade** | Rapidez da deteção. Alto = reage mais cedo; baixo = mais conservador com notas musicais. |
| **Abrangência** | Largura de cada notch (1/40 a 1/3 de oitava) e área à sua volta onde uma nova deteção aprofunda esse notch em vez de criar outro. Reduza quando houver feedback perto de notches existentes. |
| **Limpeza** | Reduz ruído de fundo e bleed de outras fontes (expansor adaptativo). |
| **Dereverb** | Encurta a reverberação da sala. |
| **Saída** | Ganho de saída (−24 a +12 dB). |
| **Live · 0 ms / Qualidade** | *Live*: latência zero (filtros IIR + expansor de 8 bandas). *Qualidade*: limpeza espectral STFT, +1024 amostras (21,3 ms a 48 kHz). O anti-feedback é sempre de latência zero. |
| **Fixar notches** | Mantém os notches colocados (ideal depois de "tocar a sala" no soundcheck). |
| **Limpar notches** | Apaga todos os notches. |
| **Rato no analisador** | Arraste um notch para o mover (fica amarelo = manual, nunca é libertado automaticamente); duplo clique para o remover. |
| **Medidores** | Entrada, redução e saída com escala e valor em dB. |
| **Low Cut / High Cut** | Filtros passa-alto e passa-baixo (12 dB/oit), ativados nas caixas por cima do gráfico. No gráfico aparecem as bolas **LC** (azul, 100 Hz) e **HC** (rosa, 10 kHz) sobre a linha central: arrastar na horizontal muda a frequência, na vertical muda a curva (Q); duplo clique repõe. Os campos ao lado aceitam valores escritos (ex.: `120`, `8k`, Q `-3`); **0 = posição inicial** (Butterworth). Roda do rato ajusta. |
| **Espectro de entrada / saída** | Linha cinzenta = entrada (antes do processamento); linha verde = saída depois dos notches. |
| **Aviso de encaminhamento** | Se o feedback continuar na entrada durante mais de 4 s apesar de um notch o estar a remover da saída, aparece um aviso vermelho: o som que chega às colunas não está a passar pelo DeLarsen (ex.: o microfone também vai direto para a PA na mesa). |
| **Presets** | Lista com presets de fábrica e do utilizador. **Importar** copia um ficheiro `.dlpreset` para a pasta de presets e carrega-o; **Guardar** grava as definições atuais. Pasta: `Documentos/DeLarsen/Presets`. |

### Como funciona
1. Um analisador FFT (4096 pontos, 87 % de sobreposição) observa o sinal **depois** dos filtros.
2. Um pico é considerado feedback quando é estreito (PNPR), domina o espectro (PAPR), se mantém na mesma frequência e **cresce** ou **toca de forma estável sem harmónicos** (voz e instrumentos têm harmónicos; o feedback normalmente não tem).
3. É colocado um filtro notch estreito (~1/10 de oitava) com −9 dB, aprofundado em passos de −3 dB se o feedback continuar (até 24 notches).
4. Os notches que deixam de ser necessários são libertados devagar ao fim de 12 s; se o mesmo feedback voltar, o tempo de retenção multiplica-se por 4 (a sala precisa daquele notch).

> Diferença para o De-Feedback / CALM: esses produtos usam redes neuronais. O DeLarsen usa DSP clássico (deteção + notches dinâmicos + expansores), muito mais leve em CPU e totalmente previsível.

### Aplicação standalone
* Abra **Options → Audio/MIDI Settings** para escolher a placa de som, entrada e saída.
* Por segurança, o JUCE arranca com a **entrada silenciada** ("Audio input is muted…"). Clique em **Settings…** e desmarque *Mute audio input* quando o sistema estiver pronto.
* Linux: suporta ALSA e JACK.

### Instalação
| Sistema | VST3 | Outros |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` | `DeLarsen.exe` (standalone) |
| macOS | `/Library/Audio/Plug-Ins/VST3/` | AU: `/Library/Audio/Plug-Ins/Components/` · `DeLarsen.app` |
| Linux | `~/.vst3/` | LV2: `~/.lv2/` · `DeLarsen` |

macOS: os binários não estão assinados/notarizados. Se o macOS bloquear: `xattr -dr com.apple.quarantine DeLarsen.app` (e o mesmo para `.vst3`/`.component`).

---

## English

### Controls
**Anti-Feedback** (max notch depth, 0 = off), **Sensitivity** (detection speed), **Width** (notch bandwidth, 1/40–1/3 octave, and the area in which a new detection deepens an existing notch — lower it when feedback appears close to existing notches), **Clean** (noise/bleed reduction), **De-Reverb** (room tail reduction), **Output**, **Live · 0 ms / Quality** (zero-latency multiband vs. STFT spectral cleanup, +21 ms @ 48 kHz), **Hold notches**, **Clear notches**. The language selector is at the top right and is remembered between sessions. In the analyser, **drag a notch** to move it (it turns yellow = manual, never auto-released) and **double-click** it to remove it. Meters show the level in dB. **Low Cut / High Cut** (12 dB/oct): tick the boxes above the graph; drag the **LC**/**HC** balls sideways for frequency and up/down for the curve (Q, 0 = initial Butterworth position), double-click resets; the numeric fields next to each cut accept typed values (`120`, `8k`, `-3`). **Input/output spectrum**: grey line = input, green = output after notches. **Routing warning**: if the feedback keeps howling at the input for more than 4 s while a notch removes it from the output, a red banner says the PA is not being fed by DeLarsen. **Presets**: factory and user presets with **Import** and **Save** (`Documents/DeLarsen/Presets`, `.dlpreset` files).

### How it works
FFT analysis of the post-filter signal finds narrow, dominant, persistent peaks that grow or ring steadily without harmonics, and places narrow dynamic notches (up to 24, −9 dB first, then −3 dB steps). Unused notches are released after 12 s; if the same frequency rings again the hold time is multiplied by 4.

### Standalone
Use **Options → Audio/MIDI Settings**. Input starts muted for safety — click **Settings…** and untick *Mute audio input*.

---

## Compilar / Build

Requisitos: CMake ≥ 3.22, compilador C++17 (Visual Studio 2022, Xcode, GCC/Clang). O JUCE 8 é descarregado automaticamente.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Linux (Debian/Ubuntu):
```bash
sudo apt install build-essential cmake libasound2-dev libjack-jackd2-dev libfreetype6-dev \
  libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev
```

macOS universal: `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`

Resultados em `build/DeLarsen_artefacts/Release/`.

### Testes / Tests
`DeLarsenTest` simula um loop acústico (microfone → DeLarsen → PA → sala → microfone) com modos de sala acima do ganho unitário, verifica falsos positivos com voz e notas sustentadas e a transparência dos dois modos.

### GitHub Actions
Cada push para `main` compila Windows x64, macOS Universal (Intel + Apple Silicon) e Linux x64. Uma tag `v*` cria uma release com os zips.

## Licença
Código do DeLarsen: MIT. O JUCE tem licença própria (AGPLv3 ou comercial) — veja https://juce.com/legal. O VST é marca registada da Steinberg Media Technologies GmbH.
