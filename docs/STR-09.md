# STR-09 — Soundboard radiation and lid

## Source and signal flow

Use String, Strike, Keytrack and a nonzero Piano knob. The Lid button
opens the same Modal used by the update dialog. Its three switches are
automatable and appended after existing MIDI Learn slots. The default
listening position faces the audience side of an open grand. Solo is a
diagnostic for the solved board band. The highest keys can be silent in
solo because the mechanical model stops at 2.5 kHz.

The [Rayleigh integral for a baffled plate](https://www.sea-acustica.es/archivo/publicaciones/Sevilla02_noi03008.pdf#page=3)
relates pressure to normal acceleration. For the [STR-06](STR-06.md)
plate and representative bay, use the normal far-field coefficient
scaled to a reference distance of one metre. The GRM jointly solves
modal mass and pressure factor A rho / (2 pi r sqrt(modal mass)).
Air density comes from CoreConstants. Integrating a sine-sine mode
over the normalized rectangle gives 4 / (m n pi²) for odd m and n,
zero otherwise. The bridge computes the change in normalized velocity
including the midpoint impulse, divided by the sample period. This
observation adds no force. Existing losses already include radiation.

One pascal per digital unit defines the board microphone gain before
the mixer. This is a recording convention. The string pickup retains
its STR-08 calibration. Solo removes that pickup with the existing
pickup smoothing. The shared board enters the dry stems, meters and
Room once at the module pan and manual depth. Only the individual
pickups follow key distance. Room handles propagation delay.

## Direction

[Jürgen Meyer, Acoustics and the Performance of Music, 5th ed., §4.5, pp. 166–168](https://doi.org/10.1007/978-0-387-09517-2)
describes high-frequency losses reaching 10 dB in some directions
under a closed lid and preserved player-side radiation above 2 kHz.
The GRM solves the amplitude ratio from that upper loss and constrains
the transition to the reported band. Using 2 kHz as a first-order
shelf corner and the open response on the player side are explicit
approximations. The prewarped bilinear split applies to the pickup
and the board after mechanical coupling. The network supplies the
coefficients outside the audio loop. No measurement identifies a
continuous polar pattern, air cavity modes, side-wall flexibility,
or a combined upright-scale board and grand lid. These remain open.

## Verification

PianoBenchmark checks the first two modal integrals, lid transmission,
a distinct audible board stem, reduced high-band share on closing
and sample equality with the player-side approximation. At MIDI 60,
velocity 120, the measured high-band shares are −25.425 and −28.417 dB.
Use the [STR-01](STR-01.md) MIDI command with --piano-closed or
--piano-board and a new WAV path for each additional listening copy.
These options apply to the musical render only.

All 13 Release suites passed with [528 finite sweep rows](str-09-baseline.csv).
For the 1147-note waltz, open / closed / board-only RMS levels were
−29.496 / −29.715 / −55.577 dBFS, high-band shares −23.190 / −25.706 /
−23.324 dB, listening gains +13.425 / +13.579 / +34.796 dB.
The matched STR-08 and STR-09 excerpts measure −13.610 dBFS RMS.

An isolated 88-note sustain run measured 2.742 / 3.525 times audio
duration for one module and 14.269 / 30.276 for four without / with
Room Key. This exceeds real time. No playback allocations occurred.
Voice storage measured 731424 bytes per slot.
