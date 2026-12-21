# Sympathetic strings | Tarab

Select a String with Keytrack enabled, then **Body → Tarab…** on that
module. Turn on **Enable tarab**. The first menu selects a tuning and
the second sets the movable tonic Sa. Each menu on the right can follow
the raga, mute a wire, or pin a particular MIDI pitch. Pinned notes
stay fixed as the tonic and raga change. **Reset all to raga** removes
every pin and mute. **Done** closes the panel. The module retains the
settings in presets, session and pattern sounds.

The keyboard convention in Monolith labels MIDI 60 as C3. The MIDI
number is shown alongside the letter, fixed-do name and Indian degree.
Accidentals use sharps in the Western columns. The swara name is relative
to Sa. Pitch placement currently follows 12-tone equal temperament.
Retuning the sympathetic set does not transpose the player's keyboard.

## SITAR-05 | Open strings and MIDI assignments

Open **Body → Tarab** or **Body → Chikari**. The first tab sets the
sympathetic tuning, direct plucks and sweep timing. The second tab
controls the open rhythm strings for the Sitar layout. **Play** assigns
the five rhythm gestures, two sweep directions and thirteen individual
rows to MIDI notes 0–127. All key names elsewhere in this guide are
defaults. C3 is MIDI 60.

Select an octave and a note in Play. If a gesture already uses that
key, the two assignments trade places. **Reset MIDI keys** restores
only the current module's original assignments. The keys travel with
the sound in presets and sessions. Older presets inherit the original
mapping. External automation can set duplicates. They appear in red,
and the first active gesture in display order wins, left column first.
Disabled actions release their keys subject to the SITAR-06 bass split. Direct play
reserves muted rows so that they remain silent.

The drawing is a schematic side view. The lower bridge follows the
[Grinnell instrument](https://omeka-s.grinnell.edu/s/MusicalInstruments/item/631).
The [Chikari references](SITAR-01.md) describe their supports above
the frets. [KKSongs](https://kksongs.org/sitar/sitar_tuning.html) places
the first Tarab next to the high Chikari in its tuning layout. The
drawing shows string families rather than measured distances or the
actual number of wires. The two bridges in the drawing describe the
instrument. The simulation still uses the shared support model below.

MIDI assignments are discrete player choices. NetworkSolver builds the
per-module lookup alongside the GRM solutions for wire geometry, nail,
mizrab and sweep rates. Changing the trigger leaves the solved pitch,
contact and timing intact. The audio thread reads this same lookup for
attacks and legato returns. The Chikari regression remaps all 20 gestures
and checks an identical rhythm stroke, endpoint keys and duplicate
priority. The 62-note SITAR-04 Valse excerpt with five manual sweeps
remains byte-identical at default assignments (+23.032 dB listening gain).

## Tuning sources

The [Grinnell College sitar](https://omeka-s.grinnell.edu/s/MusicalInstruments/item/631)
has eleven sympathetic wires on a lower bridge. [Ashwin Batish](https://raganet.com/Issues/4/sitar4.html)
describes instruments with eleven and thirteen wires. Monolith reserves
thirteen slots per module. The starting order uses the eleven-wire
[KKSongs guide](https://kksongs.org/sitar/sitar_tuning.html), including a
lower seventh and repeated tonics. For a missing degree the corresponding
wire doubles a neighbour. In a tuning with two forms of a note, the
extra form uses slot twelve. Slot thirteen is available for any pitch.
A note that would exceed the MIDI range wraps by an octave.

The selection draws on the common and well-known forms identified by
[George Howlett](https://ragajunglism.org/ragas/tags/). The links below
give the individual pitch inventories. Each entry describes an equal
temperament approximation. A raga also has characteristic movements,
emphases and intonation. Sharing the same inventory does not imply
the same melody or grammar.

| Tuning | Semitones above Sa, without duplicates |
| --- | --- |
| [Yaman](https://ragajunglism.org/ragas/yaman/) | 0 2 4 6 7 9 11 |
| [Bhairavi](https://ragajunglism.org/ragas/bhairavi/) | 0 1 3 5 7 8 10 |
| [Bhimpalasi](https://ragajunglism.org/ragas/bhimpalasi/), [Kafi](https://ragajunglism.org/ragas/kafi/), [Bageshri](https://ragajunglism.org/ragas/bageshri/) | 0 2 3 5 7 9 10 |
| [Bhairav](https://ragajunglism.org/ragas/bhairav/) | 0 1 4 5 7 8 11 |
| [Malkauns](https://ragajunglism.org/ragas/malkauns/) | 0 3 5 8 10 |
| [Bhupali](https://ragajunglism.org/ragas/bhupali/) | 0 2 4 7 9 |
| [Bilawal](https://ragajunglism.org/ragas/bilawal/) | 0 2 4 5 7 9 11 |
| [Durga](https://ragajunglism.org/ragas/durga/) | 0 2 5 7 9 |
| [Darbari](https://ragajunglism.org/ragas/darbari/) | 0 2 3 5 7 8 10 |
| [Todi](https://ragajunglism.org/ragas/todi/) | 0 1 3 6 7 8 11 |
| [Bihag](https://ragajunglism.org/ragas/bihag/) | 0 2 4 5 6 7 9 11 |
| [Desh](https://ragajunglism.org/ragas/desh/) | 0 2 4 5 7 9 10 11 |

## Physical constraints and limits

The [Sitar Factory gauge chart](https://www.sitarfactory.be/fotos/Repairs%26Maintenance/Maintenance/SITARINFOSnarenEN.pdf)
lists steel wires of 0.21, 0.23 and 0.25 mm for TARAV. The middle option
uses the existing steel entry in MaterialLibrary. A pitch and a wire
gauge alone cannot determine both length and tension. A reproducible
design assumption closes that system. Use the same tensile stress as
the open steel melody string from [STR-11A](STR-11A.md) up to a maximum
length of 910 mm, then reduce tension instead. At the extremes of the
MIDI range these are virtual wires. The lengths are not a measured peg
layout.

TarabSolver fits μ, length L, tension T, moving mass μL, stiffness
coefficient B and the normalized port in cppgrm for every MIDI note.
The equations include T = 4 μ L² f², μ = ρ π d² / 4 and port² = 2T/L.
The existing stiff-string partials preserve the first frequency, with
each port scaled by n f₁ / fₙ. The loss and its spectral slope follow the
module. Up to 32 modes are retained per wire below the engine's cutoff.
Each slot has independent state, including unisons.

These wires receive no excitation or MIDI voice. They exchange energy
bidirectionally through the [midpoint junction](STR-06.md). Piano and
guitar retain their existing plate. Where no moving plate exists,
enabling a nonempty set attaches the two-mode [guitar support](STR-11B.md)
as a proxy. The original jawari still acts on the melody wire. There is
no independent second jawari or measured gourd transfer in this model.
The two physical bridges are reduced to a common mechanical port.
Disabling tarab or muting every wire removes this extra support.

## Monitoring

The pickup samples the wire velocities at the module's listening position
using the usual mass compensation, averaged across active wires. The
level affects only this direct pickup. Mute leaves the mechanical return.
Solo isolates the direct pickup for the selected module. Other modules
can still sound. The gain is centred at unity and spans ±48 dB to cover
the measured offset of about 41 dB between the melody and isolated wires
on the listening excerpt. Changes to gain and solo are smoothed. A pin
change clears the retuned wire while preserving unchanged wires.

## Checks

At 48 kHz, the passive impulse test retained at most 0.999702 of
the initial energy after the first step. The peak fraction in the
sympathetic set was 0.001418. With the plate state cleared, the
sympathetic set drove the plate again (peak 0.02136 Pa in the test
normalization). The active set changed the first 4096 samples by
0.00360 relative RMS and incurred zero audio-thread allocations.
The neutral bank preserved all 66 reference renders.

Use the same MIDI and settings as [the piano benchmark](STR-01.md).
The following levels are from the whole 48 kHz stereo performance
before the listening gain. The last column is the energy above 2 kHz
relative to total energy. These are digital render measurements.

| `--string-profile` | RMS (dBFS) | Above 2 kHz (dB) |
| --- | ---: | ---: |
| sitar-plate | −39.65 | −12.95 |
| tarab | −39.67 | −12.94 |
| tarab-close (pickup +40 dB) | −36.72 | −15.77 |
| tarab-solo (pickup 0 dB) | −80.35 | −31.75 |

The comparison keeps the plate and jawari in all four cases.
The listening montage matches RMS across the four excerpts. The
piano control is byte-identical to STR-11B.

## SITAR-03 | Plucking individual sympathetic strings

[East Meets West, p. 75](https://etd.ohiolink.edu/acprod/odb_etd/ws/send_file/send%3Faccession%3Ducin1154446863%26disposition%3Dinline#page=75)
describes plucking the sympathetic strings with the right little finger.
[Some Typical Instruments, p. 5](https://www.sebastiangriz.com/assets/downloads/outside-europe.pdf#page=5)
describes passing its nail across the taraf to introduce a raga.

On a keytracked String module, turn on keyboard input, Enable tarab
and Play tarab. Play the KEY column from F#1 to F#2 (MIDI 42–54).
These keys address rows 1–13 in order, even when two rows sound alike.
The MIDI column gives the sounding note. A muted or empty row consumes
its key silently. Other modules keep their own routing. Disable Play
tarab, Sweep and Chikari to restore the full melody range. Existing presets default
to off. The key assignment is a performance choice. Timing and direction
come from the player's note-ons. Key release leaves the string ringing.

The [wire network](STR-11A.md) supplies mass M in kg, length L in m,
tension in N, dispersion and bridge coupling via SitarWireSolver.
PluckSolver solves the [nail contact](PLUCK.md) in the GRM. Its constraint
is t² k / m = π² / 4. With the guitar proxy m = 0.5 g and k = 3000 N/m,
release takes about 0.641 ms. The nominal 1 mm footprint is a modelling
choice. No measured pinky mass, contact width or force trace for a sitar
is assumed. Strike position follows the module. SITAR-06 isolates the nail drive.

At sample rate fs the existing pluck force F in N adds F φ / (fs √M)
to each mass-normalised modal velocity. φ is the fixed-end mode averaged
over the nail footprint divided by L, using the same contact integral as
the main string. The existing bridge step then exchanges motion with
the other wires. There is only one state per wire for sympathetic and
direct motion. A fresh pluck preserves displacement and velocity.
The Tarab pickup and Solo monitor that same state. The wheel only pulls
melody strings.

Run the Tarab test for the GRM release residual, muted and pinned
positions, velocity-squared energy at a fixed termination, keyboard
routing and allocation checks. Compare PianoBenchmark profiles
`sitar-chikari` and `sitar-tarab-play` with the same MIDI file. Bass
notes in the reserved range change their function when Play is active.

Local listening copies in `examples/listening/SITAR-03` use the same
1,147-note Valse MIDI at the original tempo (138.516 s). The following
RMS values precede listening gain. The short study uses timed MIDI
attacks to walk through Yaman in both directions.

| File | RMS (dBFS) | Listening gain (dB) |
| --- | ---: | ---: |
| tarab-before.wav | -38.42 | +19.547 |
| tarab-after.wav | -41.64 | +21.701 |
| tarab-play.wav | -51.03 | +31.030 |

## SITAR-04 | Sweeping the sympathetic strings

Select **Enable tarab** and **Sweep** with keyboard input and keytrack
enabled. Play tarab remains independent. Its disabled rows stay quiet in the
reserved bass region. Sweep defaults to off.

| Trigger | MIDI | Stroke |
|---|---:|---|
| D#1 | 39 | First occupied row to last |
| B0 | 35 | Last occupied row to first |

Each press starts a single stroke. Releasing a key lets the stroke finish.
A new stroke replaces outstanding contacts while struck wires ring on.
Changing the tuning layout cancels pending contacts. Automatic and manual
speed changes take effect at the next stroke. Equal pitches occupy distinct
rows. A muted interior row still takes time to cross. The first occupied
row sounds immediately. Empty layouts stay silent.

The right little fingernail gesture follows the SITAR-03 sources above.
The row sequence follows the tuning editor. Both directions, equal spacing
and constant crossing speed within a stroke are performance assumptions.
No measured sitar nail trajectory or transverse spacing was available
to infer a speed in metres per second.

[Freire et al., SMC 2018, table 6](https://musica.ufmg.br/lapis/wp-content/uploads/sites/9/2019/04/Freire-et-al-smc2018.pdf#page=5)
report mean intertone intervals of 5–12.5 ms for moderate guitar strums
and 16–40 ms for moderate arpeggios. The editor uses the outer values
as a continuous creative range. These guitar measurements provide a
proxy, not physiological limits on a sitar player.

PluckSolver solves both endpoint relations r Δt = 1 in the GRM, with
Δt in seconds per gap. The solve must converge with cost at most one.
Auto interpolates the solved rates from 25 to 200 gaps/s with normalized
velocity. This MIDI mapping is an instrument design choice. With Auto off,
the gap slider gives both constraints the same value (16 ms by default).
Velocity still controls nail force. Eleven contiguous strings at 16 ms
span 160 ms from the first to the last contact.

The audio thread rounds each row distance times sample rate divided by
the selected rate from the initial contact. Half samples round later.
The Tarab test compares pickup and bridge reaction sample by sample to
timed individual strikes at 44.1 and 48 kHz, with a muted second row and
a pinned last row, both directions, two velocities and both timing modes.

Local listening copies in `examples/listening/SITAR-04` use the following
levels before normalization. The 57-note Valse opening is byte-identical
with Sweep off and on. A separate version adds five manual strokes to
those same twenty seconds. Both studies use identical MIDI events.

| File | RMS (dBFS) | Listening gain (dB) |
|---|---:|---:|
| sweep-auto.wav | -51.27 | +29.960 |
| sweep-manual.wav | -52.50 | +29.765 |
| valse04-before.wav and valse04-after.wav | -42.34 | +23.084 |
| valse04-ornament.wav | -42.01 | +23.032 |

## SITAR-06 | Bass split and nail drive

On the Sitar layout, enabling Chikari, Play tarab or Sweep reserves
everything below G2 (MIDI 55, the [open melody course](STR-11A.md))
for active gestures. Unassigned keys in this zone cannot start a melody
or become a legato return. A gesture assigned above the split still
owns its key. Moving it back restores the melody there. Passive Tarab
alone leaves the full range available. Other modules route independently.

The nail now uses the engine's reference input (DEFAULT_STRIKE_FORCE
and DEFAULT_HARDNESS in CoreConstants.hpp) for both single contacts and
sweeps. These are calibration settings, not measured finger properties.
The [nail solver](PLUCK.md) still determines contact width and separation.
Only the nail input is isolated. Playing the melody harder can still
excite sympathetic strings through the bridge.

For N sounding rows the GRM solves N × share² = 1. This keeps the sum
of squared input amplitudes equal to that of one pluck at the same
velocity. The choice is a mix convention, not a prediction of radiated
energy. Muted rows use no share. The unscaled velocity still sets speed.

The local SITAR-06 A/B files pair the SITAR-04 sweep study with the
same MIDI after the change, separated by 0.5 s. Both halves use the
same listening gain (+29.960 dB Auto, +29.765 dB Manual). Over the
first nine seconds with only eleven-wire sweeps, RMS fell 9.27 dB in
Auto and 10.39 dB in Manual. The Valse comparison keeps the SITAR-05
listening gain of +23.032 dB and includes the new bass split.
