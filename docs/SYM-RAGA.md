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
