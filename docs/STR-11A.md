# STR-11A — String layouts

Choose String with Keytrack enabled. **Body** opens the shared modal. The first
menu selects a set, the second selects automatic fingering or a particular
wire numbered from the bass. The Standard / Piano entry preserves previous
presets. Strike with Piano above zero takes priority over the set. Other
exciters are intentionally available, including combinations beyond the
instruments measured here. An out-of-range stored wire number falls back to
automatic and survives switching back to a larger set.

## Measurements and assumptions

- **Guitar** uses [D'Addario EJ45C](https://www.daddario.com/en-eu/products/ej45c-pro-arte-composite-classical-guitar-strings-normal-tension)
  open-note tensions in lbf, including the composite G. Use a 650 mm scale
  as in [Woodhouse, Euphonics §7.2, Fig. 6](https://euphonics.org/7-2-choosing-strings/).
  The length and catalogue tensions form a design example. No manufacturer's
  test scale is inferred.
- **Violin** uses the G, aluminium D, A and E of
  [Larsen Original, medium, p. 1](https://larsenstrings.com/wp-content/uploads/2018/12/Larsen-String-Tension-Charts-18.pdf#page=1).
  The table specifies 325 mm and A4 at 440 Hz. The quoted kg are interpreted
  as kgf. [NIST SP 811, Appendix B.9](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b9)
  gives the force conversion conventions.
- **Wire harp** uses [Simon Chadwick, Rev. Best harp, July 2019](https://simonchadwick.net/wp-content/uploads/2019/07/Rev-Best-string-measurements.pdf),
  CC BY-SA as indicated on the chart. The numerical pin measurements are
  reordered from the bass. Length accuracy is ±5 mm. The suggested gauges
  come from surviving fragments. The brass density uses the existing
  cartridge brass entry. Two pins at 184 Hz are accessible separately.
- **Sitar** uses four melody strings in a kharaj pancham configuration.
  [KKSongs tuning guide](https://kksongs.org/sitar/sitar_tuning.html)
  supplies relative pitches. With Sa at MIDI 62, the four open notes
  from the bass are 38, 45, 50 and 55. The 910 mm scale comes from
  [Vyasarayani et al., JASA, 2009](https://doi.org/10.1121/1.3123403).
  Take the middle gauge for each of Kharaj, Laraj, Jora and Baj from
  [Sitar Factory](https://www.sitarfactory.be/fotos/Repairs%26Maintenance/Maintenance/SITARINFOSnarenEN.pdf).
  Use the library's bronze as a proxy for the unspecified bronze alloy.
  Drone, sympathetic and bridge behavior are separate from the melody layout.

## GRM constraints and audio path

StringSetSolver solves an open wire and a speaking segment per key on the
solver thread. The equation for both is T = 4 L² f² μ. Specified open tension
identifies linear density μ. For measured gauges the constraint μ = ρ π d² / 4
identifies open tension instead. Open pitch is an ideal-string target. The
existing stiff-string modes normalize their first partial to the played pitch.

On guitar, violin and sitar the automatic route selects the highest open
pitch at or below the note. Stopping shortens the wire at constant tension.
Below the lowest open note or below a forced string's pitch, tension falls
at full length. The harp retunes the nearest pin in log pitch without
shortening it. Fractional pitch follows the nearest mapped semitone's
wire, changing length continuously within that interval. Voice allocation
allows simultaneous pitches on the same course. It does not impose a
single hand position or mute every other voice using that string.

An equivalent cylinder in the selected material preserves the reference
linear mass. This is a reduced model of composite strings. Its bending
rigidity is approximate. At the standard size, diameter and tension knob
positions, the solution is the catalogue design. For knob ratios s, d, t
relative to those defaults, the live scaling is L × s sqrt(t) / d,
diameter × d and T × t s². Substitution preserves the pitch constraint.
These coordinates are artistic controls. Absolute per-note dimensions
differ from the panel's reference knobs. No network construction or memory
allocation occurs during selection on the audio thread.

## Checks

StringSet exercises all 88 keys at 44.1, 48 and 96 kHz per layout, independent
mass and frequency checks, forced wires, fractional pitch, impulse-response
differences, keytrack bypass and piano precedence. LevelCalibration checks
the default force at MIDI 48. The dry peaks in dBFS were −14.2 for guitar,
−25.2 for violin, −14.3 for harp and −15.0 for sitar.

Use the STR-01 MIDI command with `--string-profile guitar`, `violin`, `harp`
or `sitar` and a new output file. The examples use pluck except for bowed
violin, with nylon for guitar, brass for harp and steel otherwise. The
sweep always stays on the control piano. The 1,147-note Valse listening copies
use gains of +13.425 dB (piano), +23.058 dB (guitar), +29.676 dB (violin),
+22.852 dB (harp) and +23.309 dB (sitar). Piano PCM and header match STR-10
byte for byte. The short comparison uses seconds 57–62 of each non-piano
profile with matched RMS, 10 ms fades and a half-second silent separator.
