# STR-05 — Coupled piano unisons

## Data and assumptions

- [Estonia Parlour, sections 2–3](https://homes.ioc.ee/stulov/Engart.pdf).
  Keys 1–10 have one wire, 11–25 have two and 26–88 have three. This gives
  229 independent wires. All members of a course share its construction.
- [From Workshop to Concert Hall, chapter 12](https://ediss.sub.uni-hamburg.de/bitstream/ediss/6308/1/Dissertation.pdf#page=193)
  discusses 1–2 cent detuning. The reference uses the upper end as the
  **total** outer span, symmetric in cents around the STR-03 pitch. This
  choice preserves the measured-scale tuning convention. It is not a
  measurement of individual Parlour wires. Beating adds its span in cents
  to the course. The generic string and single-wire manual doublet keep
  their prior behavior.
- [Ege and Boutillon, ISMA 2010, figure 10](https://acoustics.asn.au/conference_proceedings/ICA2010/cdrom-ISMA2010/papers/p5.pdf#page=6)
  report mean synthesized mobility near 0.0013 s/kg over 100–1000 Hz.
  Using it as a purely resistive common termination across registers
  neglects phase, spatial variation and the finite bandwidth of that study.
  This estimate is a proxy pending the spatial bridge model.
- [Weinreich, coupled strings](https://www.speech.kth.se/music/5_lectures/weinreic/strings.html)
  and [Bensa et al., figure 16](https://www.researchgate.net/profile/Stefan-Bilbao/publication/10593963_The_simulation_of_piano_string_vibration_From_physical_models_to_finite_difference_schemes_and_digital_waveguides/links/02bfe51128a6c01ba6000000/The-simulation-of-piano-string-vibration-From-physical-models-to-finite-difference-schemes-and-digital-waveguides.pdf#page=11)
  motivate separate states linked through the bridge. No uncertainty
  interval or measured aftersound time is available for this scale.

## Network and reduction

The GRM solves the edge ratio r² = 2^(span/1200). Holding linear density,
length and bending rigidity fixed, a tension change contributes
n² f₁² (r² − 1) to the squared frequency of order n. The other edge uses
1/r. A triplet retains the center wire. Complete groups below the frequency
guard are kept together, even where adjacent orders overlap.

For characteristic impedance Z = √(T μ), the weakly mobile end has
reflection magnitude approximately 1 − 2 Z Y. There is one bridge visit
in 2 L √(μ/T) seconds, giving the leading amplitude loss rate Y T/L.
The GRM solves γ = min(Y T/L, b₁). The bound is a modeling constraint.
The observed STR-03 single-string loss already includes support losses.
Subtract γ from the independent damping before applying it to the common
velocity. The positive n² loss remains local.

For each order, the centered velocity discretization gives a rank-one
system with matrix I + g 11ᵀ, g = γ dt. The exact inverse subtracts
g/(1+N g) times the summed free displacement increments from every wire.
Thus common motion dissipates faster than motion whose velocities sum
to zero. Small tension differences move energy between these patterns.
This only models the resistive component within each order. Equal
normalized strike and pickup vectors preserve coherent gain. The current
force pulse and pickup are inherited from STR-04. The independent hammer
impulse per string is not measured. On crossing a course boundary the
coherent state projects onto the new normalized vector, losing orthogonal
components rather than increasing their energy.

## Verification

PianoBenchmark checks all 229 wires, the isolated reference response,
complete groups at 44.1/48/96 kHz (maximum 606 states per plane), Beating
endpoints, energy transfer from an initially moving wire and separate decay
of common and differential motion. This last test isolates the common
damper with equal frequencies and zero intrinsic losses. Fletcher errors
still describe the isolated center reference, not the combined spectrum.

On the local Release build 88 notes held by pedal took 1.615 and 2.376
times audio duration with one module, respectively without and with Room
Key. Four modules took 7.969 and 11.125. The playback path allocated
nothing. A voice slot occupies 607232 bytes. These stress settings exceed
real time. The stored benchmark is a dry module stem.

The [528 cases](str-05-baseline.csv) are finite. Attack energy range at
velocity 80 is 47.28 dB versus 44.89 in STR-04. La Valse uses 1,147 attacks,
−53.036286 dBFS dry RMS, −32.269023 dB high-band ratio and +35.840 dB
listening gain. The 57–62 s A/B has −12.862 dBFS matched RMS. A second
run including the short benchmark, render and WAV export took 32.99 s
for 138.77 s of audio and produced an identical file. Offline throughput
does not guarantee meeting each host buffer deadline.
