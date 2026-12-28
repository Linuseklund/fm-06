# P-800 – plugin för Logic (Audio Unit), VST3 och fristående app

Samma synt som webbversionen (fm-06.vercel.app/p800), utan trummaskin och sequencer – Logic sköter det.

## Bygg och installera (macOS)

```bash
cd ~ && git clone --depth 1 https://github.com/Linuseklund/fm-06.git p800-src
cd p800-src/p800-au && ./build.sh
```

Skriptet hämtar JUCE, bygger en universell AU (Apple Silicon + Intel), lägger den i
`~/Library/Audio/Plug-Ins/Components` och kör Apples validering (`auval`).
Starta om Logic och välj **AU Instruments → Linus Eklund → P-800**.

## Innehåll

- 8 röster (en DCO per röst) eller 4 röster i Double-läge (parameter 18)
- DCO 1/2 med sågtand/fyrkant och 16′/8′/4′/2′, bandbegränsade vågtabeller
- Ett gemensamt 24 dB lågpassfilter för alla röster, precis som originalet
- DEG 1–3 med sex steg, MG med fördröjning, brus, chorus
- Alla parametrar 11–77 är automatiserbara i Logic, 16 fabriksljud i presetmenyn
- Pitch bend, modhjul (vibrato) och sustainpedal

`Source/P800Engine.h` är ljudmotorn (ren C++), `test/` renderar testljud utan JUCE.

Licens: bygger på JUCE 8 (AGPLv3 eller JUCE-licens). För egen användning är det fritt.
