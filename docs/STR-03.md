# STR-03 — Piano string scale

## Inputs

- [Engelbrecht, Mägi & Stulov, Grand Piano Manufacturing in Estonia, Table 1, pp. 12–13](https://homes.ioc.ee/stulov/Engart.pdf#page=12).
  The 88 rows in PianoConstants.hpp use the Parlour scale, one string per key.
  L and strike distance l are in mm, T in N, linear density in g/m and core
  and winding wire diameters in mm. Keys 1–7 have two copper layers, 8–25
  have one, 26–88 are bare. These are published design values. Table 2
  describes different test strings. The table's last length is 50 mm,
  distinct from the example design rule of 52 mm in section 2.
- [Fletcher & Rossing, The Physics of Musical Instruments, chapter 12](https://csclub.uwaterloo.ca/~pbarfuss/The_Physics_of_Musical_Instruments.pdf#page=328).
  Approximate bending rigidity by the core alone. Use the published total
  linear density for wound strings. The added mass per metre is inferred
  by subtracting the steel core at 7860 kg/m³ (Parlour paper section 2).
  Individual layers are documented, not separately identifiable from total mass.
  Bare strings use the steel cross-section to avoid rounding the mass.
  Young's modulus comes from the existing steel entry in MaterialLibrary.
- [Bensa et al., JASA 114, equations 36–37](https://www.researchgate.net/profile/Stefan-Bilbao/publication/10593963_The_simulation_of_piano_string_vibration_From_physical_models_to_finite_difference_schemes_and_digital_waveguides/links/02bfe51128a6c01ba6000000/The-simulation-of-piano-string-vibration-From-physical-models-to-finite-difference-schemes-and-digital-waveguides.pdf#page=9).
  The single-decay fit gives a positive amplitude decay rate
  b1 + b2 (n π / L)² in inverse seconds. This is a separate instrument model,
  not a measurement of the Parlour. Revisit the effective losses when bridge
  radiation and unisons are explicit to avoid counting the same loss twice.
- [Pianos Inside Out, tuning chapter](https://www.pianosinsideout.com/tuning.pdf#page=3)
  describes 2:1 octave matching in the treble. Extending this choice across
  the keyboard is a reproducible tuning convention, not a measured tuning
  curve. A4 is fixed at 440 Hz, the steps from A4 to its second partial are
  equally spaced in log frequency, and all other octaves match the lower
  second partial to the upper first partial. The GRM retunes the wire so
  the published ideal tension is a check, not an additional exact constraint.
  No per-key measurement uncertainty is available.

## Solver and controls

Select String, Strike, Keytrack and steel on module 1 with the default
dimensions, loss, strike point and brightness. Disable the other modules.
The Piano knob uses the existing Shape parameter. Zero keeps the generic
string, including for presets with a Shape LFO. At full scale each key
uses one representative wire. Unisons and shared bridge motion are pending.

[PianoScaleSolver](../src/core/piano/PianoScaleSolver.cpp) solves each key with
cppgrm outside audio processing. With length L, steel diameter d and
Young's modulus E, the bending term D is π³Ed⁴/(64L²). The network enforces
B T = D and fₙ = n √((T + n²D)/μ)/(2L) for the first two partials. It fixes
one partial according to the tuning convention above and infers the other,
tension, dispersion, additional winding mass per metre and loss coefficients.
Design tension initializes the solve. The normalized cost limit of one is
a numerical check using the existing exact relation tolerance. No probability
or measurement precision is implied.

The immutable scale stores ratios against the generic GRM steel map.
Fractional keys and intermediate knob values interpolate positive ratios
in log space and losses and strike positions linearly. Outside MIDI 21–108
the end correction is held. Different materials and knob positions deform
this reference and are creative controls. They have no Parlour calibration.
The generic velocity output multiplies by modal mass, cancelling the inverse
mass of the force drive. The piano uses the solved A4 wire mass for all
keys at neutral controls. This sets a common digital gain, with no claim
of calibrated sound pressure or soundboard radiation.

## Verification

Run GrmMonolithTests with `--only PianoBenchmark --piano-full` and the MIDI
arguments in [STR-01](STR-01.md), using a fresh WAV path. PianoBenchmark now
selects Piano at full scale. It checks the mass balance, gain, strike point,
all modal frequencies and positive losses on 88 keys, 76 octave constraints
and A4. [All 528 observations](str-03-baseline.csv) are finite.

| Metric | STR-02 | STR-03 |
| --- | ---: | ---: |
| Attack energy range across 88 keys, velocity 80, pedal up (dB) | 79.47 | 43.98 |
| Attack energy drop from MIDI 21 to 108 (dB) | 77.14 | 20.49 |
| Attack energy drop from 105 to 106 (dB) | 14.13 | 3.03 |
| Held-out partial MAE, MIDI 21 (cents) | 20.87 | 127.36 |
| Held-out partial MAE, MIDI 31 (cents) | 244.95 | 57.69 |
| La Valse dry RMS (dBFS) | −41.046904 | −50.472818 |
| La Valse high-band ratio above 2 kHz (dB) | −41.745457 | −31.090035 |
| Listening gain (dB) | +22.181 | +33.557 |

At the two winding transitions, attack energy rises by 1.15 and 1.90 dB
at velocity 80. The loudest key is MIDI 49 and the softest is MIDI 108.
The remaining range and brighter spectral balance warrant listening.
The [Fletcher observations](https://physics.byu.edu/download/publication/1504)
are independent of this scale. The core-only approximation fares worse on
A0. Inferring winding rigidity from another instrument would confound length,
tuning, terminations and construction. Matching partial measurements for the
same wires are needed to identify that contribution.

The listening files use the same 1,147 attacks, 6,661,120 stereo frames
at 48 kHz and 24 bits. The A/B repeats seconds 57–62 with 10 ms fades,
0.5 seconds of silence between versions and matched RMS of −13.72 dBFS.
The full copies are separately peak normalized to −1 dBFS. No EQ is applied.
