## DeLarsen v0.2.0

**PT** · Supressor de feedback (efeito Larsen) e limpeza de som para áudio ao vivo — **VST3 / AU / LV2** e **aplicação standalone** para Windows, macOS e Linux. Interface em **Português e Inglês**.

**EN** · Live feedback (Larsen) suppressor and cleaner — **VST3 / AU / LV2** plugin and **standalone app** for Windows, macOS and Linux. **Portuguese and English** interface.

### Interface (Português)
![DeLarsen — Português](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-pt.png)

### Interface (English)
![DeLarsen — English](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-en.png)

### Novidades / What's new
- **Arrastar notches com o rato / Drag notches with the mouse** — no analisador, arraste um notch para o mover. Passa a manual (amarelo) e não é libertado automaticamente. / In the analyser, drag a notch to move it; it becomes manual (yellow) and is never auto-released.
- **Duplo clique remove o notch / Double-click removes a notch**
- **Novo potenciómetro "Abrangência" / New "Width" knob** (1/40 – 1/3 oitava/octave) — largura de cada notch e área onde uma nova deteção aprofunda um notch existente em vez de criar outro. Com valores baixos, frequências de feedback próximas de notches existentes recebem o seu próprio notch. / Notch bandwidth and the area in which a new detection deepens an existing notch. With low values, feedback close to existing notches gets its own notch.
- **Deteção melhorada perto de notches existentes / Better detection near existing notches** — os notches re-centram-se na frequência medida e só absorvem deteções dentro da sua área. Teste com modos a 930/1000/1075 Hz: 3 notches separados com 1/10 oct (antes: 1). / Notches re-centre on the measured frequency and only absorb detections inside their area.
- **Medidores com dB / Meters with dB** — escala e valor numérico em dB em Entrada, Redução e Saída. / Scale and numeric dB readout on Input, Reduction and Output.
- **"Criado por: Tiago Ventura"** no cabeçalho / in the header.

### Downloads
| Ficheiro / File | Conteúdo / Contents |
|---|---|
| `DeLarsen-Windows-x64.zip` | `DeLarsen.vst3`, `DeLarsen.exe` (standalone) |
| `DeLarsen-macOS-Universal.zip` | `DeLarsen.vst3`, `DeLarsen.component` (AU), `DeLarsen.app` — Intel + Apple Silicon, macOS 10.13+ |
| `DeLarsen-Linux-x64.zip` | `DeLarsen.vst3`, `DeLarsen.lv2`, `DeLarsen` (standalone, ALSA/JACK) |

### Notas / Notes
- Sessões guardadas com a v0.1.0 abrem normalmente; o novo parâmetro começa em 1/10 oct (o mesmo comportamento da v0.1.0). / Sessions saved with v0.1.0 load normally; the new parameter starts at 1/10 oct (same behaviour as v0.1.0).
- Standalone: a entrada arranca **silenciada** por segurança — clique em **Settings…** e desmarque *Mute audio input*. / Input starts **muted** for safety — click **Settings…** and untick *Mute audio input*.
- macOS: binários não assinados / unsigned binaries: `xattr -dr com.apple.quarantine DeLarsen.app`
