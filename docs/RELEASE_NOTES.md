## DeLarsen v0.1.0 — primeira versão / first release

**PT** · Supressor de feedback (efeito Larsen) e limpeza de som para áudio ao vivo — **VST3 / AU / LV2** e **aplicação standalone** para Windows, macOS e Linux. Interface em **Português e Inglês**.

**EN** · Live feedback (Larsen) suppressor and cleaner — **VST3 / AU / LV2** plugin and **standalone app** for Windows, macOS and Linux. **Portuguese and English** interface.

### Interface (Português)
![DeLarsen — Português](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-pt.png)

### Interface (English)
![DeLarsen — English](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-en.png)

### Funcionalidades / Features
- **Anti-Feedback** — deteção automática por FFT e até 24 filtros notch dinâmicos, latência zero / automatic FFT detection with up to 24 dynamic notches, zero latency
- **Sensibilidade / Sensitivity** — rapidez da deteção / detection speed
- **Limpeza / Clean** — redução de ruído de fundo e bleed / noise and bleed reduction
- **Dereverb** — encurta a reverberação da sala / shortens room reverb
- **Modos / Modes** — *Live · 0 ms* (expansor de 8 bandas / 8-band expander) e/and *Qualidade / Quality* (STFT, +21 ms @ 48 kHz)
- **Fixar notches / Hold notches** e/and **Limpar notches / Clear notches**
- Analisador de espectro com marcação dos notches, medidores de entrada, redução e saída / spectrum analyser with notch markers, input/reduction/output meters

### Downloads
| Ficheiro / File | Conteúdo / Contents |
|---|---|
| `DeLarsen-Windows-x64.zip` | `DeLarsen.vst3`, `DeLarsen.exe` (standalone) |
| `DeLarsen-macOS-Universal.zip` | `DeLarsen.vst3`, `DeLarsen.component` (AU), `DeLarsen.app` — Intel + Apple Silicon, macOS 10.13+ |
| `DeLarsen-Linux-x64.zip` | `DeLarsen.vst3`, `DeLarsen.lv2`, `DeLarsen` (standalone, ALSA/JACK) |

### Notas / Notes
- Standalone: a entrada arranca **silenciada** por segurança — clique em **Settings…** e desmarque *Mute audio input*. / Input starts **muted** for safety — click **Settings…** and untick *Mute audio input*.
- macOS: binários não assinados. Se forem bloqueados / unsigned binaries, if blocked: `xattr -dr com.apple.quarantine DeLarsen.app`
- Primeira versão: os parâmetros de deteção ainda vão ser afinados com testes em sala real. / First version: detection settings will be tuned with real-room tests.
