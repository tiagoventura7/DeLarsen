## DeLarsen v0.3.0

**PT** · Supressor de feedback (efeito Larsen) e limpeza de som para áudio ao vivo — **VST3 / AU / LV2** e **aplicação standalone** para Windows, macOS e Linux. Interface em **Português e Inglês**.

**EN** · Live feedback (Larsen) suppressor and cleaner — **VST3 / AU / LV2** plugin and **standalone app** for Windows, macOS and Linux. **Portuguese and English** interface.

### Interface (Português)
![DeLarsen — Português](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-pt.png)

### Interface (English)
![DeLarsen — English](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-en.png)

### Novidades / What's new
- **Low Cut e High Cut / Low Cut and High Cut** — filtros passa-alto e passa-baixo de 12 dB/oitava, sem latência, ativados nas caixas por cima do gráfico. / 12 dB/octave high-pass and low-pass filters, zero latency, enabled with the boxes above the graph.
- **Bolas LC e HC no gráfico / LC and HC handles in the graph** — com um Cut ativo aparece uma linha a meio do gráfico com a curva de resposta e as bolas **LC** (azul, 100 Hz) e **HC** (rosa, 10 kHz). Arrastar na horizontal muda a frequência; na vertical muda a curva (Q). Duplo clique repõe. / A centre line with the response curve and the **LC** (blue) and **HC** (pink) balls. Drag sideways for frequency, up/down for the curve (Q). Double-click resets.
- **Campos numéricos / Numeric fields** — frequência e Q ao lado de cada Cut, com escrita manual (ex.: `120`, `8k`, `-3`) e roda do rato. **0 = posição inicial** da curva (Butterworth); positivo = ressonância no corte, negativo = curva mais suave. / Frequency and Q next to each cut, typed values and mouse wheel. **0 = initial curve position** (Butterworth).
- **Presets** — lista com 8 presets de fábrica (Voz em palco, Palestra / conferência, Microfone de lapela, Sala reverberante, Igreja, Música ao vivo, Tocar a sala…) e presets do utilizador, com botões **Importar** e **Guardar**. Ficheiros `.dlpreset` em `Documentos/DeLarsen/Presets`. / 8 factory presets plus user presets with **Import** and **Save** buttons. `.dlpreset` files in `Documents/DeLarsen/Presets`.

### Anteriores / Previous
- v0.2.0: arrastar e remover notches com o rato, potenciómetro Abrangência, medidores em dB. / Drag and remove notches, Width knob, dB meters.

### Downloads
| Ficheiro / File | Conteúdo / Contents |
|---|---|
| `DeLarsen-Windows-x64.zip` | `DeLarsen.vst3`, `DeLarsen.exe` (standalone) |
| `DeLarsen-macOS-Universal.zip` | `DeLarsen.vst3`, `DeLarsen.component` (AU), `DeLarsen.app` — Intel + Apple Silicon, macOS 10.13+ |
| `DeLarsen-Linux-x64.zip` | `DeLarsen.vst3`, `DeLarsen.lv2`, `DeLarsen` (standalone, ALSA/JACK) |

### Notas / Notes
- Sessões das versões anteriores abrem normalmente; Low Cut e High Cut começam desligados. / Sessions from earlier versions load normally; Low Cut and High Cut start off.
- Standalone: a entrada arranca **silenciada** por segurança — clique em **Settings…** e desmarque *Mute audio input*. / Input starts **muted** for safety — click **Settings…** and untick *Mute audio input*.
- macOS: binários não assinados / unsigned binaries: `xattr -dr com.apple.quarantine DeLarsen.app`
