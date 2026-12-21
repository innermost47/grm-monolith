# Sitar meend | Pitch wheel

Select a String with Keytrack enabled and the **Sitar** string set. Pushing the
MIDI pitch wheel up pulls the played wire sideways along its parda (fret), as in a
*meend*. The note bends up the way a sitar does. The bend starts slowly and
accelerates. The wheel's top uses the same reach as keyboard legato, at most
seven equal-tempered semitones. Moving below wheel centre adds no pull.
To play a descending meend, push the wheel up before the note, then let it
return. For example, hold the wheel fully up, strike MIDI 60, then ease the
wheel back to centre for G to C on the same fret. Both the pluck force
calculation and the resonator use the GRM frequency at contact. No second
stroke is needed. A lower key alone still cannot create a prior pull.

The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is. A released note keeps the pull it had, so its release never bends, even with no loss and no damper. Sequencer notes are not pulled.

Only a module set to Sitar responds. The tarab (sympathetic wires) are never
pulled. They keep their tuning and answer the bent note as it passes their
pitches. A note that sounds on an open string has no parda under it and does
not bend.

## Model

The parda shortens the wire to a speaking length *L* (parda to bridge). The
rest of the wire, *B*, lies between the nut and the parda. Pulling the wire
sideways by *d* at the parda slants both segments. The wire slides over the
parda and the nut in the idealised model. Equal tension in both segments is an assumption.

- elongation: ΔL = √(L² + d²) − L + √(B² + d²) − B
- tension (Hooke): T = T₀ (1 + (EA / T₀) · ΔL / (L + B))
- played frequency: f / f₀ = √(T / T₀) · L / √(L² + d²)
- lateral force held by the finger: F = T (d / √(L² + d²) + d / √(B² + d²))

*T₀*, *EA / T₀*, *L* and *B* come from each note's GRM network
(`MeendSolver::fretted`). The network uses the wire gauges, materials and
speaking length already used for the sitar (STR-11A), and the open tuning. The
parda stops the wire at the open string's tension. The pitch bend changes the
tension and the slanted speaking length after the note has picked its wire and
parda (`NoteScaling::pulled`). It never selects another note or wire.

## Limits of the pull

The first of three limits sets the reach of each stopped note.

1. **The parda's end.** Replacement sets of 20 sitar frets are sold at 90 to
   98 mm across the neck ([Vadyam, 9 cm](https://www.amazon.com/Sitar-Frets-pieces-length-thickness/dp/B0826PZPDV),
   [98 mm set](https://www.amazon.com/Sitar-Parda-pieces-length-thickness/dp/B09Q22S7QY),
   [Terrapin Trading, 92 mm](https://terrapintrading.co.uk/product/full-set-20-brass-sitar-frets-indian-instrument-repair-spares-92mm/)).
   Monolith takes the shorter, 90 mm. It assumes that the wire starts at the
   middle of the fret, which leaves 45 mm of travel. These are retail figures,
   not measurements of one instrument.
2. **The finger's force.** [Weisser & Demoucron, POMA, footnote 1](https://doi.org/10.1121/1.4896467)
   describe a meend reaching up to a fifth. Monolith uses a perfect fifth
   (3/2) as a calibration target on the main string. The GRM estimates the
   smallest lateral force that plays a fifth on any of the 20
   pardas of the main string. That force then limits every other note.
3. **The keyboard ceiling.** The [ESitar study, section 2](https://www.mistic.ece.uvic.ca/publications/2007_ismir_sitar.pdf)
   reports bends up to a fifth. For keyboard compatibility the GRM solves
   for a ratio of 2^(7/12) if the first two limits allow it. The calibration
   ratio of 3/2 is about two cents higher. The wheel scales the remaining
   displacement after a key pull. Both controls share a single endpoint.
   At a lower physical limit the wheel stops there. A higher MIDI target
   needs a fresh stroke.

With the current wires, the identified force is **40.8 N**. The easiest parda
is the fifth of the main string (G3 wire, steel 0.30 mm, 70.6 N), where the
45 mm travel reaches 7.1 semitones. Near the nut, the short segment *B* would
let 45 mm reach 14 semitones. The force needed there is much larger, and the
finger stops at 4.5 semitones.

| Main string | Parda reach (45 mm) | With the finger force |
| --- | --- | --- |
| Parda 1 | 13.9 st | 4.49 st |
| Parda 5 | 7.1 st | 7.02 st before the 7.00 st MIDI ceiling |
| Parda 12 | 5.8 st | 5.81 st |
| Parda 20 | 6.3 st | 6.33 st |

The bronze bass wires use the cast bell bronze of `MaterialLibrary` (E 100 GPa)
until a measured wire alloy is available. Their reach follows from the same
force.

### Measurement limits and sensitivity

The [luthier's account of fret placement, step 13](https://www.hacklemanshop.com/uploads/1/8/9/6/18963913/sitar_making.pdf)
describes individual adjustment. The table indexes semitone positions on
the model, not surveyed positions of twenty tied frets. The 8–11 mm
[action at the high fret](https://www.sitarfactory.be/maintenance/jawari/)
is a vertical clearance. It cannot determine the lateral travel.
[An analysis of guitar strings, equations 7 and 8](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0102088)
also distinguishes stopping force from bending force. No guitar force
measurement is transferred to the sitar.

Running the GRM inverse calculation again at 90, 92 and 98 mm nominal
fret lengths, assuming half the length is usable, gives 40.84, 40.84
and 37.86 N respectively. These are minimum forces compatible with the
calibration target under those assumptions. There is no direct force
measurement here. One observed fifth cannot identify both the player's
strength and the available lateral travel independently.

## Parda contact and acoustic evidence (21 December 2026)

[Arvind Parikh](https://panditarvindparikh.org/ANP/articles/music-related/origin-of-the-sitar/)
distinguishes a lateral pull on one fret from movement between frets.
The [meend spectrogram and pitch tracks, figures 2 and 10](https://mansoorkhansitar.wordpress.com/wp-content/uploads/2017/09/nccsubmissionfinal1.pdf)
describe the instrument's combined output. Weisser and Demoucron study
sympathetic resonance. Neither isolates sound radiated by the wire rubbing
on the fret. [Players reporting creaks](https://forum.chandrakantha.com/post/creaking-sitar-during-meend-8666236)
also describe bridge or fine tuner movement. These reports cannot assign
a noise level to the parda.

The GRM pitch constraint alone cannot identify friction, surface roughness
or the transfer from contact force to radiated sound. The engine therefore
adds no independent noise source. This leaves actual audibility open.
To test it, record repeated pulls and releases on one parda with and without
plucking, tracking lateral motion and force. Compare synchronous fret and
bridge vibration with the microphone signal, with the tarab damped and free.
Check any fitted contact model against held-out pulls at other speeds.

## Not modelled yet

- Friction at the finger and on the parda, which would make the tension
  differ between the two segments.
- A smaller pull near the nut where the hand has less room.

## Verification

`MeendTest` checks:

- Hooke's law at a small pull, a monotonic pull, and the observed fifth at the easiest parda.
- Laws on stopped sitar notes only.
- At MIDI 60 the wheel measures +6.998 semitones against +7.000 from the law. Wheel down gives 0, and a guitar module is not affected.
- Bit-identical output on an open string with the tarab ringing.
- Exact digital silence for a held fretted note pulled and released with zero pluck force.
- Only held notes follow the wheel, and a released note keeps its pull.
- A live pull settling at +6.97 semitones and returning within 2 cents.
- No allocation on the audio thread.

## Keyboard voicing

Select String with KT enabled, then Body, Sitar and One voice per string - Legato.
For the listening example use Pluck, a steel mizrab, Tarab on and Damper at zero.
Hold MIDI 60, play 67, then release 67 while holding 60. The wire returns to
its starting pitch. MIDI 45 can ring independently throughout the gesture.

For a **pre-pulled attack**, press MIDI 60 and 67 together, hold both,
then release 67 while holding 60. The lower key selects the fret. The
upper key sets the starting pull. When both arrive before the first
sample, the upper key also sets the attack velocity in either MIDI order.
The same interpretation applies to Mono - Legato on a single wire.

For a **chord**, press MIDI 60, 64 and 67 together in any order. The
highest held note sounds. Release 67 to land on 64, then release 64 to
land on 60. Releasing 64 first skips that landing. Any number of keys
can participate within the same wire's GRM reach. Each release follows
the selected automatic or manual travel time.

The grouping window lasts 16 ms from the first note-on and closes on
the first release within the chord. Extra keys never extend it. This is
a MIDI performance choice to accommodate slightly staggered fingers.
[Goebl and Parncutt](https://www.ofai.at/~werner.goebl/papers/goebl_parncutt_smpc2001.pdf)
describe onset asynchronies in piano chords. The window is a design
choice for this controller, independent of the mechanics of the mizrab.

The first sample is never delayed. Once sound has started the initial
velocity is retained. The model updates contact force only while the
pick is still pushing. After separation it can retune the ringing wire
without another stroke. Already rendered samples cannot be changed.
Ordinary legato after the window retains last-key priority. Separate
courses in per-string mode remain independent. An unreachable interval
follows the normal new-stroke rule.

Polyphonic remains the default. Mono gives priority to the last held key across
the module. One voice per string applies that priority separately to each wire
selected by the string map, falling back to polyphony without a set. Both modes
re-attack unless Legato is selected. Other instruments use the existing glide.

For overlapping sitar keys on one stopped wire the engine inverts the GRM
pitch ratio by bounded bisection. The wheel uses the remaining pull. An open
wire, a wire change or an unreachable target requires another stroke. A key
below the starting fret also requires another stroke. Each stroke starts a
new key history for that sitar voice. Only keys connected on the current
fret can return when the top key lifts. Other wires and modules retain
their own history. An explicit wheel pull before a stroke remains possible.

## Open-string krintan

Select Pluck, Sitar and One voice per string - Legato. Hold the open
melody string (MIDI 55 with zero transposition). After the stroke, tap
60, 62 or 67 on the same wire and lift each while keeping 55 down.
Other courses remain available. Release 55 to leave this fingering.

[Arvind Parikh](https://panditarvindparikh.org/articles/music-related/origin-of-the-sitar/)
describes the left-hand hammer in krintan after a single right-hand
stroke. [Tim White](https://www.musicnode.com/sitar.orchestration.html)
also describes pulling off with the fretting finger. The held open key
is a controller adaptation of these movements. The sources do not specify
a repeated open-string pattern or the player's impact force.

The GRM solves speaking length on the selected wire and the [finger pad](PLUCK.md)
contact. On a hammer-on the pad spans the end of the new speaking length.
The half-sine pulse lasts half the pad oscillator period. On a pull-off
the departing finger plucks at the old stop on the longer segment. MIDI
attack velocity controls hammer impulse and serves as a proxy for release
strength. Both movements retain the resonator state. Only the initial
stroke uses the selected pick. The 20-semitone window approximates the
model's fret positions. The seven-semitone meend limit applies to lateral
pulls, not to this change of speaking length.

## Meend timing

Auto Meend is on by default for sitar legato. Turn it off to set a travel
time per module (1–2000 ms, initially 160 ms). The value is read when a new
gesture starts. This control does not delay a pluck or smooth the pitch wheel.

**Observations.** S. Chiruthapudi, [ISMIR 2022, page 2, figures 3 and 1](https://archives.ismir.net/ismir2022/latebreaking/000022.pdf),
shows two recorded whole-tone gestures. To reproduce the estimates, rasterize
page 2 with pdftoppm at 9600 pixels high. Follow the moving upper partials
from their departure to their next plateau, excluding stationary tarab lines.
Horizontal coordinates below are pixel estimates relative to the plot origin.

| Direction | Time axis | Width | Moving span | Estimated travel time |
|---|---|---:|---|---:|
| Ma to Pa | 3.502 s | 2112 | 80–180 | 166 ms |
| Dha to Pa | 3.912 s | 2128 | 110–195 | 156 ms |

These are visual estimates from two examples. The analysis window is 50 ms.
The small difference cannot establish that descents are generally faster.
Neither finger travel nor the corresponding MIDI performance was measured.

**Keyboard mapping.** The GRM solves the lateral travel D0 for a whole tone
on the model's main wire at MIDI 60 as a reproducible reference. For each
direction let B be the observed bend time and A the time from the start of
the plot to arrival. The network solves K D0 = B²/A. Given the travel D
from the current pull and the elapsed time I since the last key transition
on that voice, use T = sqrt(K D I). This is the geometric mean of a constant
finger speed estimate B D/D0 and a rhythmic estimate B I/A. Cap T at I and
apply the control limits. Using I as a proxy for A and giving the two estimates
equal weight are design choices. Velocity still belongs to the attack.

**Motion.** [Flash and Hogan (1985)](https://graphics.cs.cmu.edu/nsp/course/15-464/Fall05/papers/flashHogan.pdf)
model minimum-jerk hand motion. Applying it to lateral finger displacement
is a modelling assumption. For normalized time u the GRM solves the coefficients
of a u³ − b u⁴ + c u⁵ for unit travel, zero final velocity and zero final
acceleration. The audio thread evaluates this curve against the per-fret
law at the control rate. Interrupted gestures restart from the current pull,
with zero initial speed. The network never runs on the audio thread.

The Meend test exercises a seven-semitone pull, a descent, last-key return,
an eight-semitone re-attack at MIDI 60, a separate bass wire and pedal handling
alongside a polyphonic module. Timing tests check both calibration points,
the response to key spacing and travel, and a round trip with 320 ms
per direction. Compare PianoBenchmark profiles `sitar-legato` and `sitar-manual`.
