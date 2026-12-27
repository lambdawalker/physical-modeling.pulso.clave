# Madera · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:57:15.631908+00:00 · source `b7731f684bcd` · plug-in SHA-256 `fc407fcf385ab5df6218a0a790d31c2a444af3f61a78953542982a976e092b04`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 4 | 0.5468 | 0.5468 | +0.0000 | 0.8860 | 0.2004 | 4.04 |
| provisional | 8 | 0.5578 | 0.5578 | +0.0000 | 0.9221 | 0.2205 | 2.35 |

## Strokes

108 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| hand-percussions-set-2 | 96 | Clave 2 | 60 | Grenadilla center | provisional | 0.6100 | +0.0000 | 2484 → 1794 | 20 → 30 | 0.0627 | 0.0587 |
| hand-percussions-set-1 | 84 | Woodblock 1 | 60 | Large block | provisional | 0.5892 | +0.0000 | 1096 → 815 | 15 → 25 | 0.0637 | 0.0530 |
| bongos-set-2 | 96 | Clave | 60 | Grenadilla center | verified | 0.5841 | +0.0000 | 2161 → 1794 | 25 → 30 | 0.0560 | 0.0747 |
| bongos-set-1 | 96 | Clave | 60 | Grenadilla center | verified | 0.5841 | +0.0000 | 2161 → 1794 | 25 → 30 | 0.0560 | 0.0747 |
| hand-percussions-set-4 | 96 | Clave 4 | 60 | Grenadilla center | provisional | 0.5809 | +0.0000 | 2753 → 1794 | 25 → 30 | 0.1335 | 0.0529 |
| hand-percussions-set-2 | 84 | Woodblock 2 | 60 | Large block | provisional | 0.5755 | +0.0000 | 1319 → 815 | 15 → 25 | 0.0540 | 0.0366 |
| hand-percussions-set-3 | 96 | Clave 3 | 60 | Grenadilla center | provisional | 0.5724 | +0.0000 | 2591 → 1794 | 30 → 30 | 0.0319 | 0.0931 |
| hand-percussions-set-1 | 96 | Clave 1 | 60 | Grenadilla center | provisional | 0.5619 | +0.0000 | 2167 → 1794 | 25 → 30 | 0.0470 | 0.0945 |
| timbales-set-2 | 96 | Clave block | 60 | Yellow polymer center | verified | 0.5212 | +0.0000 | 852 → 1159 | 30 → 25 | 0.0665 | 0.0418 |
| hand-percussions-set-3 | 84 | Clave Block | 60 | Yellow polymer center | provisional | 0.5185 | +0.0000 | 857 → 1159 | 30 → 25 | 0.0698 | 0.0407 |
| timbales-set-1 | 96 | Clave block | 60 | Yellow polymer center | verified | 0.4980 | +0.0000 | 1392 → 1159 | 10 → 25 | 0.1212 | 0.0541 |
| hand-percussions-set-5 | 96 | Clave Africana | 60 | African Hollow | provisional | 0.4537 | +0.0000 | 1586 → 1300 | 20 → 35 | 0.1133 | 0.0627 |

## Reproduce

Run `Pulso/tools/benchmark/run Madera` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
