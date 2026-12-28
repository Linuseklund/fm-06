# P-800 FX

Knob FX for the MPC Sample (and an insert effect on other standalone MPCs) by Linus Eklund.
The signal path of the P-800 synth applied to any sample:

drive -> 24 dB resonant low-pass (two cascaded biquads, like the P-800's shared VCF)
swept by the MG (triangle LFO) -> P-800 stereo chorus -> level.

| Knob | Normal | SHIFT held |
|---|---|---|
| K1 | Cutoff (40 Hz – 18 kHz) | MG Rate (0.1–20 Hz) |
| K2 | Reso | MG Depth (±3 octaves) |
| K3 | Chorus | Drive |

Parameter 0 is the output Level (not on a knob; the MPC nudges parameter 0 on load).
Programs: P-800 Chorus (default, loaded by the MPC Sample), Poly Sweep, Dark Pad, Acid Wobble.

CPU: two biquads per channel, one modulated delay; light on any MPC.
Licence: MIT. Written from scratch; no third-party DSP.
