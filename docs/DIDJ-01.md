# DIDJ-01 — Didgeridoo mouth load

Factory Didgeridoo selects the two-branch tract on Alpha. Beta retains the
membrane and the original Lips profile. The per-module host parameter
`lip_didj` is appended, defaults off and is saved with the sound. There is
no new panel control. Vowel traverses the path below. Amount scales both
the existing load coupling and aspiration. At zero, the two profiles give
the same output.

## Physical references and limits

* [Fletcher et al., JASA 119, 1205–1213 (2006), sections II A–B, Fig. 2d,
  Table I and Fig. 3](https://www.phys.unsw.edu.au/music/people/publications/Fletcheretal2006a.pdf)
  give a simplified high-tongue model. Two series RLC branches in parallel
  with the glottis and lungs have impedance **minima** near 1500 and
  2500 Hz, Q 10 and characteristic impedance 4 MPa s/m³. The intervening
  impedance maximum opposes lip flow. The lung resistance is 2 MPa s/m³,
  with glottal inertance from 5 mm effective length and 20 mm² aperture.
* [Tarnopolsky et al., JASA 119, 1194–1204 (2006), Figs. 4–7](https://pubmed.ncbi.nlm.nih.gov/16521780/)
  compare the tract and radiated sound. [Full study](https://www.phys.unsw.edu.au/music/people/publications/Tarnopolskyetal2006.pdf#page=6).
  High tongue gives strong impedance peaks, typically 2–10 MPa s/m³.
  Low tongue gives weaker contrast. The observed peaks around 1.5, 2.1
  and 2.8 kHz in one player are distinct from the branch frequencies.

## Controller mapping

These are synthesis hypotheses, not a measured continuous tongue trajectory.

| Vowel | Effective diameter | Branch frequencies | Interpretation |
| --- | --- | --- | --- |
| 0 | 20 mm | 1071, 1786 Hz | Open tract approximated by a tracheal extension |
| 0.5 | 10 mm | 1071, 1786 Hz | Narrow passage, same tuning |
| 1 | 10 mm | 1500, 2500 Hz | Fletcher Table I |

The first segment isolates constriction. Characteristic impedance scales
inversely with area, using the approximate diameters in II B. The second
segment changes effective cavity compliance and inertance together at
constant characteristic impedance. The frequency span uses the ratio
1.5/2.1 of adjacent observed maxima as a design proxy. The experiment
does not establish this as the motion of a single peak. Equivalent
acoustic compliance represents volume here. No absolute anatomical volume
can be recovered from these constraints alone. Nose retains the existing
cheek and inhalation gesture and selects the open end. The papers do not
supply an independent nasal branch for this playing gesture.

For every endpoint and branch cppgrm solves three log constraints,
1/√(LC) = 2πf, R/L = 2πf/Q and √(L/C) = Z. Log interpolation preserves
these relations between anchors. The shared tables are warmed during
voice pool construction. Audio uses the trapezoidal network and the existing
implicit valve solve. The downstream port is Monolith's normalized
mechanical drive-point admittance. Its units are m/s/N. The coupling gains
and the existing breath voicing remain instrument calibrations. This is
not an absolute SPL prediction or a reconstruction of the paper's tube.

## Verification

Run GrmMonolithTests with `--only Exciter,PresetLibrary` from the repository
root. Set GRM_DIDJ01_AB to a fresh WAV path for the optional listening test.
Exciter measures the discrete impedance using a two-sample flow probe,
checks motion at 44.1, 48 and 96 kHz, compares both profiles at zero Amount
and varies the downstream load with identical valve history. At 48 kHz the
1450 Hz impedance grows from 0.95 to 2.66 MPa s/m³ between the first two
positions. The last position gives 3.31 MPa s/m³ at 2025 Hz.

Four six-second takes share MIDI 38, velocity 0.72, note-off at 5.5 s,
48 kHz stereo and one 24-bit listening gain (+0.847 dB).

* 0 and 6 s start legacy and new Alpha solos. Call and active Alpha LFOs
  are off, Amount is full. Vowel follows 0, 0.5, 1, 0.5, 0 at one-second
  intervals, then Nose turns on at 5 s.
* 12 and 18 s start legacy and new factory layers with Beta restored.
  Alpha LFO 4 sweeps Vowel at 0.5 Hz around 0.5, full depth.

Measure the mono sum divided by two, Hann window from 0.2 to 0.9 s into
each position, zero padded to 48000 samples. Compare summed squared FFT
magnitudes within ±100 Hz of each centre. From 7 to 8 s the dominant
40–150 Hz bin stays at 80 Hz. Energy near 1450 Hz rises 13.0 dB and energy
near 2025 Hz falls 12.7 dB. The room, harmonics and radiation all contribute
to these output bands. They are not direct impedance measurements.
