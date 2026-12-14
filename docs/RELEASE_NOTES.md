## DeLarsen v0.4.0

**PT** · Supressor de feedback (efeito Larsen) e limpeza de som para áudio ao vivo — **VST3 / AU / LV2** e **aplicação standalone** para Windows, macOS e Linux. Interface em **Português e Inglês**.

**EN** · Live feedback (Larsen) suppressor and cleaner — **VST3 / AU / LV2** plugin and **standalone app** for Windows, macOS and Linux. **Portuguese and English** interface.

### Interface (Português)
![DeLarsen — Português](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-pt.png)

### Aviso de encaminhamento / Routing warning
![DeLarsen — aviso](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-routing-pt.png)

### Interface (English)
![DeLarsen — English](https://github.com/tiagoventura7/DeLarsen/raw/main/docs/screenshot-en.png)

### Novidades / What's new
- **Deteção corrigida quando o apito domina a sala / Fixed detection when the howl dominates the room** — com um apito forte num ambiente silencioso, a média do espectro era "puxada" pelo próprio apito e o notch deixava de aprofundar (ficava a -9 dB). Agora a referência ignora os bins mais fortes nesses casos: no teste, o notch aprofunda até -33 dB. Voz e música continuam sem falsos positivos. / The spectrum mean was pulled up by the howl itself and notches stopped deepening (stuck at -9 dB); now they reach -33 dB in the same test, with no new false positives.
- **Espectro de entrada / Input spectrum** — linha cinzenta com o sinal antes do processamento, por trás da linha de saída (verde). / Grey line with the unprocessed input behind the output line.
- **Aviso de encaminhamento / Routing warning** — se o feedback continuar na entrada durante mais de 4 s enquanto um notch o remove da saída, aparece um aviso vermelho: o som das colunas não está a passar pelo DeLarsen (ex.: microfone também enviado direto para a PA). / Red banner when the howl persists at the input while a notch removes it from the output: the PA is not fed by DeLarsen.
- **Rótulos dos notches legíveis / Readable notch labels** — já não se sobrepõem entre si nem ao contador de notches (passam para a linha seguinte, com fundo escuro). / Labels no longer overlap each other or the notch counter.

### Downloads
| Ficheiro / File | Conteúdo / Contents |
|---|---|
| `DeLarsen-Windows-x64.zip` | `DeLarsen.vst3`, `DeLarsen.exe` (standalone) |
| `DeLarsen-macOS-Universal.zip` | `DeLarsen.vst3`, `DeLarsen.component` (AU), `DeLarsen.app` — Intel + Apple Silicon, macOS 10.13+ |
| `DeLarsen-Linux-x64.zip` | `DeLarsen.vst3`, `DeLarsen.lv2`, `DeLarsen` (standalone, ALSA/JACK) |

### Notas / Notes
- Para o DeLarsen eliminar o feedback, as colunas têm de receber **só** a saída do DeLarsen (o microfone não pode chegar à PA por outro caminho). / The speakers must receive **only** DeLarsen's output.
- Standalone: a entrada arranca **silenciada** por segurança — clique em **Settings…** e desmarque *Mute audio input*. / Input starts **muted** for safety.
- macOS: binários não assinados / unsigned binaries: `xattr -dr com.apple.quarantine DeLarsen.app`
