#!/bin/bash
# Bygger P-800 som Audio Unit (Logic), VST3 och fristående app på macOS.
set -e
cd "$(dirname "$0")"

if ! xcode-select -p >/dev/null 2>&1; then
  echo "Installerar Xcode Command Line Tools – kör skriptet igen när installationen är klar."
  xcode-select --install; exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
  if command -v brew >/dev/null 2>&1; then
    brew install cmake
  else
    python3 -m pip install --user --quiet cmake
    export PATH="$(python3 -c 'import site;print(site.USER_BASE)')/bin:$PATH"
  fi
fi

echo "==> Konfigurerar (hämtar JUCE första gången, tar en stund)…"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
echo "==> Bygger…"
cmake --build build --config Release -j "$(sysctl -n hw.ncpu)"

AU="$HOME/Library/Audio/Plug-Ins/Components/P-800.component"
VST="$HOME/Library/Audio/Plug-Ins/VST3/P-800.vst3"
for b in "$AU" "$VST"; do [ -d "$b" ] && codesign --force --deep -s - "$b" >/dev/null 2>&1 || true; done

echo "==> Uppdaterar macOS lista över Audio Units…"
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
auval -v aumu P8hn Lnse | tail -3 || true

echo ""
echo "Klart! Starta om Logic och välj P-800 under AU Instruments → Linus Eklund."
echo "Den fristående appen finns i build/P800_artefacts/Release/Standalone/"
