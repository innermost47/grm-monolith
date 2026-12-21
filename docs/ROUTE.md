# Module inputs

The keyboard and step player have independent voices. Both switches are
stored per module and default to on. KT is separate from input selection.

| KB | SQ | Direct excitation |
|---|---|---|
| On | On | Keyboard and sequencer |
| On | Off | Keyboard only |
| Off | On | Sequencer only |
| Off | Off | None. The body can still receive energy through a coupling. |

Turning a source off releases its held notes and cancels pending attacks.
Re-enabling it waits for a new event. A disabled step also breaks a slide.
The global pattern launcher still consumes MIDI notes in pattern mode.
Each step checks the routing of the sound loaded for that pattern. Input
selection is discrete. The GRM continues to solve the bodies and coupling.

Auto tanpura is a separate transport-driven source on a Tanpura set. The table above describes the two manual routes when Auto tanpura is off.

## Four-string tanpura timing study

[Clayton, Observing entrainment in music performance, table 4](https://oro.open.ac.uk/2701/1/Obs_Ent_MusSciFINAL.pdf#page=51)
reports mean intervals between successive plucks of Tanpura R, the
four-string instrument in the study. These are measurements from one
performance. They do not establish a universal clock or a tempo lock.
The [existing instrument](STR-11B.md) supplies the scale and jawari.

| Stroke | MIDI in the study render | Onset (s) | Interval to next (s) |
|---|---:|---:|---:|
| Pa | 43 | 0.00 | 0.77 |
| Sa | 48 | 0.77 | 0.66 |
| Sa | 48 | 1.43 | 0.61 |
| Low Sa | 36 | 2.04 | 0.96 |

The local ROUTE listening study repeats the mean cycle four times at
velocity 84 using PianoBenchmark's tanpura profile and a timed MIDI file.
The velocity and key lengths are listening choices. The two middle notes
share a MIDI pitch and automatic wire selection in that offline study.

## Auto tanpura

With key tracking and the Tanpura set selected, Auto tanpura starts with
the transport. KB and SQ remain independent. Stop releases the strings
and resets the cycle. Select a single wire to hear only its own stroke.
Each of the four wires has its own preallocated voice, including the two
unisons. This lets a previous Sa ring under the next one. Each module
keeps its own position in the cycle. The instrument uses the module's
exciter, bridge, jawari and coupling settings.

The GRM solves sample intervals on the model thread from the measured
time ratios and the sample rate. The audio thread counts samples using
rounded cumulative boundaries. At 48 kHz the gaps are 36960, 31680,
29280 and 46080 samples. No humanization or BPM scaling is applied.
Velocity 84 is the listening reference above. The new listening example
uses three automatic cycles and one second of decay.

The Valse regression uses the SITAR-06 five-sweep MIDI. The output is
byte-identical to the previous benchmark at the same +27.194 dB gain.
The tanpura listening gain is +22.543 dB. Neither changes engine levels.
