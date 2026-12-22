# DIDJ-02 — Coupled calls and cheek breathing

Factory Didgeridoo now uses Alpha alone, with the DIDJ-01 tract and the
new `lip_phonation` host switch enabled. The switch is appended, defaults
off and is stored per module. Old sounds retain the previous valve and
30 ms envelope. Factory Sitar already has a membrane on Beta. The renders
in [DIDJ-01](DIDJ-01.md) describe the earlier routing, explicitly restored
by that comparison test.

## Evidence

* [Tarnopolsky et al., JASA 119, 1194–1204 (2006)](https://pubmed.ncbi.nlm.nih.gov/16521780/),
  [Figs. 10–11 and accompanying text](https://www.phys.unsw.edu.au/music/people/publications/Tarnopolskyetal2006.pdf#page=9).
  Mouth pressure spans 0.8–2 kPa and flow 0.1–0.3 L/s. During nasal
  inhalation the cheeks supply air, the palate isolates the lower tract
  and the radiated amplitude falls. The authors report difficulty measuring
  tract impedance in this configuration. Their 70 Hz drone plus 105 Hz
  sung example motivates the combination-frequency test.
* [Fletcher et al., JASA 119, 1205–1213 (2006)](https://www.phys.unsw.edu.au/music/people/publications/Fletcheretal2006a.pdf#page=8),
  sections II, VI, equations 14–16 and 28. Half-wave valve motion and the
  product of two openings generate sum and difference frequencies. The
  3:2 and 5:2 examples motivate the middle and upper calls.
* [UNSW, didjeridu acoustics](https://www.phys.unsw.edu.au/jw/GoodDidj.html)
  describes the switch of air supply. [Wolfe, musical acoustics](https://www.phys.unsw.edu.au/jw/reprints/Wolfe-OUP-handbook.pdf#page=18)
  relates tongue release, pressure and lip oscillation during brass transients.
  It does not specify a didgeridoo attack duration.

## Implementation and assumptions

Call interpolates between an open glottis and a half-wave pulse. The
pulse gates the available flow area. Its zero-mean component also drives
the series lung/glottis branch of the DIDJ-01 network. Both the current
balance and the state update use the same source pressure. Amount
interpolates between direct pressure and the loaded tract. The two paths
are a reduced synthesis model. No recording or animal-specific vocal
template is involved. Call Pitch tracks the selected bore resonance in
semitones, with the existing 15 ms motion smoothing. Free lips can detune
from this reference. The code does not force the output into a pitch grid.

Two cppgrm networks are solved during pool construction. Low pressure is
paired with low flow and high pressure with high flow. This correlation is
an assumption. Log interpolation over the existing velocity and force
effort preserves the power relations. Let P and U denote pressure and
flow, and P0 and U0 their low endpoints.

| Quantity | Constraint | Low to high effort |
| --- | --- | --- |
| Relative pulse pressure | R lung × U / P | 0.25 to 0.30 |
| Cheek pressure ratio | P0 / P | 1 to 0.4 |
| Cheek aperture ratio | U0 / U × √(P / P0) | 1 to 0.527 |
| Reserve time | V / U | 658 to 219 ms |
| Attack ramp | Q / (π × 70 Hz) × (P/U) / (P0/U0) | 22.7 to 18.9 ms |

The effective reserve V is inferred from the previous 380 ms control at
the geometric mean flow (65.8 mL). This is a design reference, not a
measured cheek capacity. Depletion uses the playing flow as a demand
proxy. The aperture relation uses Bernoulli scaling at the low-flow
endpoint. The attack uses the existing lip oscillator Q of 5 as a time
scale. Neither the ramp nor a tongue contact duration was measured on a
player. There is no separate tongue impact or anatomical nasal resonator.

Nose starts one finite gesture on its rising edge. The voice and lower
tract fade out while the cheek reservoir drives the lips. The existing
turbulence source is retained. Release of Nose or exhaustion of the
reserve restores pulmonary drive. Releasing and pressing again gives
another pulse. No independent automatic rhythm is added.

## Drone and bore revision

[UNSW describes the lip termination](https://www.phys.unsw.edu.au/jw/didjeridu.html).
The factory patch now selects ClosedTubeTopology with the cylindrical
reference dimensions from Fletcher Table I (1.3 m length, 20 mm radius).
NetworkSolver solves the fundamental and impedance from the geometry.
The nominal first mode is 65.35 Hz with the existing end correction.
Key tracking remains enabled. Excitation and pickup are at the closest
available positions to the pressure and velocity antinodes (0.01 and
0.99). The drive position LFO is disconnected. The old Call setting
of 0.694 and its LFO are both off by default. Call remains available.
Alpha mix moves from 0.517 to unity to compensate for the level change.
These are preset choices. User presets retain their saved control values.

With coupled phonation enabled, the existing coloured aspiration enters
the glottal RL branch and reaches the lip valve through the tract. This
source location is a modelling assumption. The local jet remains at the
lips. There is no added sub oscillator or output bass shelf.

Set GRM_DIDJ_BODY to a new WAV path for a factory take (MIDI 36, 38, 43
at velocity 0.72 for 1.75 s every 2 s), followed by MIDI 38 with Amount
at full and Vowel at 0, 0.5 and 1. The local corps-ab.wav prepends the
original six-second take rendered before the revision. The two factory
takes are matched at −12.67 dBFS stereo RMS. The final vowel passage
shares the new take's gain. In the central second of each note, mono
Hann-windowed FFT energy at 40–140 Hz relative to 2–20 kHz changes from
23.9 / 20.6 / 20.8 dB to 33.9 / 31.3 / 31.1 dB. This measures spectral
balance, not an absolute sub-bass increase. The automated test separately
checks stereo low-pass and high-pass energies using BandEnergy.

## Pulse revision using the two supplied recordings

The previous bass ratio did not distinguish broadband turbulence from
periodic energy. The supplied monolith-didgeridoo.mp3 has a strong
fundamental but weak sixth and eighth partials. The reference
real-didgeridoo.mp3 has strong, changing groups of harmonics. Its side
to mid ratio over the file is about −34 dB versus −17 dB in Monolith.
This does not support increasing stereo width to recover that movement.

The MP3s are local analysis inputs only. Decode at 48 kHz, average the
two channels, use a 250 ms Hann window and a zero-padded 192000-point
FFT. Locate the strongest bin within 4 Hz of 65 Hz for the reference,
71 Hz for the plugin. For each harmonic measure peak magnitude within
8 Hz of the predicted frequency relative to the fundamental.
tools/didj/radiation_profiles.py generates the three profiles in
DidjConstants.hpp. It keeps the 43 consecutive windows whose fundamental
is within 20 dB of the loudest. It sorts them by the power-weighted
order of harmonics 4–76 and splits them into three groups of 14 or 15.
Each profile is the mean power of its group, rounded to the nearest dB.
Their order follows the shift of upper energy towards 2.4 kHz. No audio
or phase samples are stored. These observations include microphone, room and codec.
They do not identify a unique tube geometry or anatomical tongue pose.

* The bank supplies the first three partials and its original full output.
  The additional radiated component is a reduced harmonic model for
  closed tube Lips with both didgeridoo switches on, excluding Toot.
  Following Fletcher II equations 24–27, the low-frequency radiation
  resistance scales with frequency squared. For each profile cppgrm
  estimates relative equivalent flows from n² |Un/U1|² and measured
  power ratios. Rendering converts these back to pressure amplitudes.
  This calibrates a spectral envelope, not an independent prediction.
  Extending this scaling across the upper harmonics is an approximation.
* A trapezoidal resonator of Q 1 tracks the first mode velocity. It is
  wide because the lips play about 8 % above the bore mode. Its
  quadrature pair drives cosine and sine recurrences for orders 4–76.
  The quadratic phase law is a synthesis choice, see the next revision. The added signal has
  no autonomous clock, fades with modal energy, and tapers at the
  configured Nyquist margin. It is summed before room processing and
  does not alter the mechanical coupling between modules.
* The GRM solves a pressure ratio ρ(U/S)²/(2P) with the existing 20 mm²
  glottis and breath endpoints. This scales the previous turbulence
  generator by 0.019–0.068. Using dynamic pressure as a noise scale is
  a modelling choice, not a measured turbulence intensity.
* The factory patch sweeps Vowel with LFO 1 at 0.4 Hz and full depth
  around 0.5. Amount is full. This periodic demonstration is an artistic
  setting, not a performance reconstruction. Disable LFO 1 for manual
  articulation. The previous historical figures below predate this change.

Run PresetLibrary with GRM_DIDJ_PULSE pointing to a fresh WAV path.
The first six seconds hold MIDI 36 at velocity 0.72. The second six
add two calls and one breath. GRM_DIDJ_BODY still renders three notes
and three vowel positions. Tests now check H6 and H8 against the adjacent
spectral gaps instead of treating all energy above 2 kHz as noise.

Median levels in fifteen 250 ms windows starting at 0.5 through 4.0 s
relative to the fundamental are −37.1 and −37.8 dB in the supplied
Monolith MP3 and −15.5 and −15.0 dB in the new factory WAV. The median
of the middle third of gaps between orders 12–40 falls from −58.6 to
−66.3 dB. This is a spectral proxy, not an isolated noise track.
The comparison uses different recordings and is not a controlled
same-performance experiment. The local comparison file plays the first
four seconds of the supplied Monolith, new factory and real instrument
in that order, each at approximately −12.24 dBFS stereo RMS.

## Brightness revision with Call at zero

The first profiles came from single windows at 10, 3 and 6 seconds. Across
250 ms windows, the standard deviation of the H4–H12 levels is 3.7 to
8.1 dB in the reference. In the factory drone it is 1 to 2 dB for most
of these partials, with H7 and H9 reaching 6.1 and 4.9 dB. Their mean
power exceeds the median level by 4.6 dB for H4–12 and by 2.8 dB for
H13–40. Single windows therefore lowered the drone below the measured
average. Mean power per group follows the energy over time instead.

Energy is summed over each band from n − ½ to n + ½ times f0 and expressed
relative to the fundamental band. The mono 0.5 s Welch analysis covers 0.5
to 5.5 s of a held MIDI 36, with Call at zero and two Vowel LFO cycles.

| Condition | H4–12 | H13–40 | Centroid / f0 |
| --- | --- | --- | --- |
| Reference recording, 0.5–8.5 s | −1.0 dB | −12.2 dB | 4.63 |
| Factory, 50 m room, previous profiles | −9.6 dB | −18.7 dB | 2.00 |
| Factory, 50 m room, mean-power profiles | −3.9 dB | −17.9 dB | 3.13 |
| 2 m room, mean-power profiles | −1.2 dB | −12.3 dB | 4.35 |

The match in the 2 m room was a coincidence of that room's response to
one note. The next section measures four notes and corrects the source.
The reference recording includes its own microphone, room and codec.

PresetLibrary measures the held factory note over 0.25–5.25 s, left
channel, with Hann-windowed Goertzel bins. At this stage the previous
table gave −10.1 dB for H4–12 and the current table −5.2 dB. Exciter checks that DidjRadiation renders each profile within
0.5 dB at 44.1, 48 and 96 kHz. The local file brillance-ab.wav plays the
previous factory drone, the new one and the reference, each for 5.5 s at
−12.24 dBFS stereo RMS, separated by 0.5 s of silence.

## Body, growl and room revision

Four held notes (MIDI 31, 36, 38, 43) in a nearly dry room showed the
source itself below the reference, by about 10 dB for H13–40 and 13 dB
above H40. The table was not reached at the output for two reasons.

* All harmonics shared one phase. The sum had a crest factor of 11 to
  12 dB, against 8.4 dB (median of 100 ms windows) in the reference. The
  compressor and the tube stage flattened that pulse and its upper
  partials. Each harmonic n now lags by π × 0.25 × n² / 76, a group delay
  spread of about half a drone period. The value 0.25 is chosen so that the three
  profiles average 8.4 dB. It is not a measured bore dispersion.
* The tracker of Q 5, tuned to the bore mode, lost about 2 dB because
  the lips play about 8 % above it. Its Q is now 1.

| Nearly dry, Vowel 0.5, four notes | H4–12 | H13–40 | above H40 |
| --- | --- | --- | --- |
| Before | −8.1 dB | −21.8 dB | −35.0 dB |
| After | −6.5 dB | −16.1 dB | −26.0 dB |

**Growl.** The radiated harmonics ignored the voice, so calls added a few
fixed lines to a clean drone. Fletcher et al. (2006) take the flow as the
product of both openings. The existing glottal aperture now multiplies
the radiated harmonics, divided by its root mean square over one voice
period. That keeps the mean power for unrelated tones. The level
compensation is a synthesis choice. In 0.4 s windows, energy more than a
quarter order away from the harmonics, relative to all energy between
orders 3.5 and 24.5, moves from −12 / −13 dB to about −3 dB on the 3:2 call of the final patch.
Growling windows of the reference mostly lie between −2 and −12 dB, clean ones below
−23 dB.

**Factory patch.** The former room was 50 m wide with tiles, marble and
hard plaster. Its low resonances changed the drone from note to note. The
patch first moved to an 8 m wood-lined room, then to the 12 m one
described under Keyboard tuning. The source stands at 0.3 m. LFO 3 varies the rate of the Vowel LFO at 0.153 Hz
(depth 0.35) and LFO 4 moves Call Pitch at 0.647 Hz (depth 0.08, about one
semitone, silent when Call is zero). No random source is used, and a note
always repeats the same gesture. These are artistic settings.

At this stage, held MIDI 36 gave −1.1 dB for H4–12 and −12.1 dB for H13–40.
The whole reference gives −1.3 and −12.1 dB, but it includes growls. Its
clean windows give −9.0 and −16.7 dB.

**Tests.** PresetLibrary requires H4–12 above −6 dB, H13–40 above −17 dB, a
peak below 0.84 and a vowel contour correlation below 0.7 at 2.5 s. Exciter
checks the growl sidebands and the level at 44.1, 48 and 96 kHz.
LipsUi covers the Lips and Snares pages. `GrmLipsUiTests --preview` writes
both pages to lips-preview.png.

Local files at −14 dBFS stereo RMS: bourdon-ab.wav (previous, new,
reference, 5.5 s each) and grondement-ab.wav (same order, 5.7 s each).

## Keyboard tuning

Outward lips sound above the air column that carries them. In this model
the closed tube drone was 129 to 133 cents above the played note at
neutral tension, from MIDI 24 to 60. Breath, vowel, Amount and Loss moved
it by less than 20 cents, Lip Tension by about 54 cents over its full range.

With both didgeridoo switches on, a keytracked tube or cone is now cut
1.29 semitones lower, as a maker cuts the bore for its drone. The note is
within 4 cents on the closed tube, 6 on the cone and 20 on the open tube at
neutral tension. Lip Tension still bends the pitch. Call Pitch now counts
from the drone that is heard instead of the bore mode, so a fifth is a
fifth above the played note. While a strong call sounds, the lips are still
pulled about 40 cents down, as before. Bores without key tracking keep
their own pitch, and sounds without the switches are unchanged.

The factory patch adds a Tune of −0.11 semitone for its higher tension. The
drone is within 4 cents of the note from MIDI 24 to 50.

The lower drone put MIDI 36 on a resonance of the 8 m room. Twelve notes
(MIDI 33 to 44) were compared in twelve rooms. The patch uses a 12 m room
with wood walls, carpet and an acoustic tile ceiling, half furnished. Over
those notes H4–12 averages −3.7 dB with a standard deviation of 1.4 dB
(3.1 dB in the 8 m room) and H13–40 averages −15.7 dB. Its mix is 0.5, which
keeps the peak below the test limit.

PresetLibrary checks three notes within 15 cents. Local files:
accord-bourdon-ab.wav and accord-grondement-ab.wav (before tuning, tuned,
reference).

## Mouth size

In 100 ms windows of the reference, the level of the bands from 0.7 to
3 kHz spans 8 to 12 dB between its 10th and 90th percentiles, and the
strongest peak between 0.9 and 3.2 kHz moves between about 950 and
2390 Hz. The factory drone spanned 2 to 4 dB. Its radiated harmonics came
from averaged profiles that ignored the mouth cavities.

**Evidence.** [Tarnopolsky et al. (2006)](https://www.phys.unsw.edu.au/jw/reprints/Tarnopolskyetal.pdf)
measured tract impedance in players. With the tongue near the palate it
has maxima between 1 and 3 kHz, which take energy out of the sound.
[Fletcher et al. (2006)](https://www.phys.unsw.edu.au/jw/reprints/Fletcheretal.pdf)
give the network used here. No source was found that measures the air
volume of the mouth during this gesture. The volume range is an assumption.

**Model.** Mouth Size scales the compliance of the cavities, which is
proportional to the air volume, from 1/4 to 4 times the neutral one.
Resonances follow the inverse square root, so they move from half to twice
their frequency. The knob acts on the lip load and on the radiated
harmonics. Harmonic n is multiplied by |1 + Z0/R| / |1 + Z/R|, where Z is the
mouth impedance, Z0 the same at neutral size and R a source resistance.
At neutral size nothing changes.

R was estimated on the 43 reference windows. Each window was fitted with
one tongue position, one mouth size, a free level and a spectrum common to
all. The mean flow resistance of the lips, 7.3 MPa s/m³, leaves 4.07 dB of
rms residual and 1.0 MPa s/m³ leaves 3.71 dB. The common spectrum alone
leaves 4.39 dB, and the same freedom with the harmonics scrambled 4.25 dB.
Mouth size therefore explains part of the motion, not all of it. Narrowing
the passage together with the volume fitted less well and was not kept.

**Result** for the factory patch at MIDI 36. Levels are relative to the 0.3–0.7 kHz
band, ranges run from the 10th to the 90th percentile.

| | 0.7–1.3 kHz | 1.3–2 kHz | 2–3 kHz | 3–4.5 kHz |
| --- | --- | --- | --- | --- |
| Mean level, reference | −12.9 dB | −19.6 dB | −21.8 dB | −29.4 dB |
| Mean level, factory patch | −13.6 dB | −21.3 dB | −24.5 dB | −31.2 dB |
| Range, reference | 12.1 dB | 8.3 dB | 9.1 dB | 8.5 dB |
| Range, factory patch | 8.7 dB | 16.9 dB | 8.8 dB | 5.7 dB |

The 0.3–0.7 kHz band itself spans 13.0 dB, against 14.8 dB in the reference.
LFO 5 moves Mouth Size over its whole range at 0.93 Hz. The Vowel LFO depth
is 1 and the mix 0.40. These are artistic settings. Local file:
bouche-ample-ab.wav (depths 0.8, then 1).

**Compatibility.** `lip_mouth` is appended and defaults to neutral. Its LFO
target sits before the LFO-to-LFO ones, whose stored indices are shifted
when an older sound is loaded. A host that automates LFO Target itself sees
a longer list. Lip Tension stays in the EXCITATION section, which leaves
five knobs in the LIPS row.

**Tests.** Exciter checks the 2 kHz to 1 kHz balance of three sizes at 44.1,
48 and 96 kHz, PresetLibrary the swing around 1 kHz of the held note, Vocal
the target migration, ControlEffect that the knob is heard. Local files:
bouche-bourdon-ab.wav and bouche-grondement-ab.wav (before, after,
reference) and bouche-tailles.wav (large to small in five steps, 1.5 s
each, without LFO, Vowel 0.5).

## Earlier reproduction protocol

Run GrmMonolithTests with `--only Exciter,RealtimeAllocation,PresetLibrary`.
Set GRM_DIDJ02_AB to a fresh WAV path before running. The 48 kHz stereo
24-bit file concatenates three eight-second takes with a single gain.
Active Alpha LFO destinations are cleared for this controlled comparison.

| Start | Take |
| --- | --- |
| 0 s | Coupled mode with Call at zero |
| 8 s | Previous call and breath with the DIDJ-01 tract |
| 16 s | Coupled voice, breath and attack |

Each take starts with MIDI 38 at velocity 0.72. At 1, 2 and 3 seconds
the voiced takes use ratios 1:2, 3:2 and 5:2. The low octave is a musical
stress test. Nose is pressed at 4 s and released at 4.5 s. Call returns
to zero at 5 s. Two short attacks at velocities 0.4 and 1 follow at
6 and 6.75 s. These are comparison settings, not the untouched preset.

## Historical checks before the pulse revision

The listening copy uses +1.014 dB across all takes. In the coupled take
the mono mean RMS falls from −12.5 dBFS at 19.9–20.0 s to −18.2 dBFS
at 20.1–20.2 s, with continuous output. This is a relative render check.
It does not calibrate microphone SPL.

At 44.1, 48 and 96 kHz the controlled test imposes sinusoidal downstream
motion at 70 Hz and a 105 Hz source. Both 35 and 175 Hz appear above
the unvoiced 35 Hz reference. This test isolates mixing and does not
assume that a free drone stays exactly at 70 Hz. The separate reservoir
test checks sustained flow and recovery with Nose still held. The
allocation tracker reports zero audio-path allocations with coupled Lips
enabled on Alpha.

## Highs above the measured harmonics

The three profiles stop at harmonic 76, so a drone on C2 radiated nothing above 5 kHz. Eight recorded drones
(Freesound previews 167378, 272165, 381396, 437396, 726861 and 748750, Wikimedia Commons "Didgeridoo sound" and "21922 anton drone-key-d") were compared
with the factory preset over long-term Hann spectra, in dB of the whole:

| Band | Recordings | Preset before | Preset now |
| --- | --- | --- | --- |
| 6.4–9.6 kHz | −39 to −50 | −75 to −80 | −41 |
| 9.6–12.8 kHz | −45 to −58 | −80 to −90 | −47 |
| 12.8–16 kHz | −50 to −68 | −92 | −55 |

Harmonics 77 to 220 now continue each profile at −13 dB per octave, the mean slope of these recordings from 5 to
14 kHz (`tools/didj/upper_slope.py`). This is an extension fitted to other instruments than the one behind the profiles, not a measurement of it.
The recordings are lossy previews from unknown microphones and rooms. `ExciterTest` keeps the preset inside their span.
