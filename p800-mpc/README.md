# P-800 för MPC Sample

MPC Sample laddar bara effekter (Knob FX) från Akais MPC Plugin Builder SDK, inte instrument. Därför finns P-800 här i två delar:

- **P-800 FX** – Knob FX: P-800:s 24 dB resonansfilter med MG-svep, drive och chorus. Lägg mappen i `plugins/` i
  [inmusic-software/mpc-plugin-builder-sdk](https://github.com/inmusic-software/mpc-plugin-builder-sdk) och kör
  `python3 tools/build.py "plugins/P-800 FX"`.
- **sample-pack** – renderar P-800:s fabriksljud till 24-bitars WAV på C3 med samma ljudmotor som Logic-pluginet:
  `g++ -O2 -std=c++17 -o pack pack.cpp && mkdir -p out && ./pack`.
