# STR-08 — Local dampers, CC64 and unplayed strings

## Physical scope

[Lehtonen et al., JASA 126, EL49–54](https://www.researchgate.net/publication/26702890_Analysis_of_the_part-pedaling_effect_in_the_piano)
measured a 1573 mm C1 string with a pad from 192 to 290 mm relative to
the agraffe. They report multiple pad shapes and note-dependent decay.
This implementation transports the measured fractional footprint across
the damped register. It assumes uniform pressure. The [Yamaha action
description](https://www.yamaha.com/en/musical_instrument_guide/piano/mechanism/mechanism003.html)
illustrates the damper mechanism. The pad is an effective dissipative
felt contact using the existing Damper rate scale from CoreConstants.
There is no measurement of this set's felt stiffness or contact pressure.
Hammer felt coefficients are not reused for these pads.

The GRM solves normalized center c and width w from both edges. A local
viscous loss is proportional to squared mode shape. The average of
2 sin²(nπx) over the footprint is 1 − cos(2nπc) sinc(nπw).
The regression checks this against quadrature. Orders 6 and 7 have
overlaps 0.313 and 0.358 respectively. The model captures low damping
around order 7 but does not reproduce its measured advantage over order 6.
The [small grand convention](https://timbreandorchestration.org/isfee/extreme-orchestration/keyboard/piano)
places the last pad at E-flat 6. Higher notes remain free on release.

## Controls and coupling

Piano uses a linear remaining pressure fraction 1 − CC64 / 127 for
released notes. This is a controller convention. The paper's measured
height steps of 0.08 ± 0.01 mm cannot calibrate an arbitrary MIDI pedal.
The switch threshold for sustain bookkeeping and generic modules stays
at 64. Values 0 and 127 give full contact and full lift. Unplayed damped
keys join the bridge only at full lift. The measured three-phase contact
and lateral decay would require separate direction-dependent losses.
No key, pedal or damper noise samples or artificial noise were added.
Calibrating them requires isolated mechanical recordings with pedal
position, impact velocity, microphone geometry and a noise floor.

The unplayed bank retains one coherent oscillator per order within the
STR-06 band on the reference scale. Its coupling scales as the square
root of the number of unison members. It participates in the same passive
midpoint exchange as the played strings. The next strike projects stored
motion onto the explicit unison members. At pedal closure the dormant
damped states are cleared. Directly played strings use the localized decay
law. No extra MIDI voices or independent Room Key paths are created.
The unplayed reduction uses the reference dispersion and losses and
does not track every creative modulation of the active notes.

## Checks

PianoBenchmark checks the pad integral, ordered release energies for
three lift values, the undamped boundary, passive energy exchange and
transfer from an unplayed course to a struck one. PersistentStrings
tests sustain, repeated keys, reset and allocations. The 88-note Release
stress run measured 2.825/3.539 times audio duration for one module and
13.246/16.252 for four without/with Room Key, with zero allocations.
These settings exceed real time. Voice storage is 731360 bytes per slot.

All 13 Release suites passed, including 66 legacy comparisons. See the
[528 cases](str-08-baseline.csv). The 1147-note benchmark measured
-29.554 dBFS RMS and -23.158 dB high-band ratio. The listening copy
uses +13.625 dB gain. Both comparison excerpts measure -13.511 dBFS RMS.
