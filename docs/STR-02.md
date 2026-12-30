# STR-02 — Persistent struck strings

## Scope and physical basis

[Chaigne and Askenfelt, Numerical simulations of piano strings I, p. 1116](https://people.cs.uchicago.edu/~ridg/stabil/pianostring.pdf#page=5)
describe a repeated blow applied to a moving string. STR-02 retains the
modal displacement histories when the next strike arrives. It does not
implement that paper's finite difference solver or nonlinear hammer.
The current Strike pulse is still prescribed. A new strike replaces any
unfinished pulse. Bidirectional hammer contact belongs to STR-07.

[NetworkSolver](../src/core/bodies/NetworkSolver.cpp) solves the material and body
network. [NoteMapSolver](../src/core/bodies/NoteMapSolver.cpp) solves each note's
dimensions against its fundamental and the string family constraints.
A persistent keyboard requires a solved note map on every active module,
all set to String, Strike and Keytrack, with at least one keyboard input.
The identity is the module and MIDI key, independent of the current
render slot. MIDI channels share the keyboard as before. This routing rule
is discrete. It adds no measured parameters. The audio recurrence remains
the existing modal integrator with coefficients derived from the solved
geometry. No optimisation is run in the audio callback.

## State and limits

- [KeyboardVoices](../src/core/engine/KeyboardVoices.cpp) retains at most one
  non-fading slot per key in this layout. A repeated attack resets the
  excitation and release flags while keeping the resonator, compressor
  and Room Key paths. CC64 release leaves a newly held key alone.
- The full MIDI range is addressable. Slots are allocated together before
  playback and only sounding slots are mixed. A released silent string
  returns to rest under the existing retirement rule. There is no common
  soundboard or excitation of unplayed strings yet.
- Other layouts retain the eight-voice policy. The sequencer keeps its own
  independent voice. Switching layouts fades duplicate or excess voices.
- This is not a reduction in the number of modes. The pool reserves 130
  slots including two fade slots. On this Windows x64 Release build the
  slots occupy about 14.3 MiB per engine, excluding the room and other
  engine state. The additional memory is reserved even for mixed layouts.

## Verification

Run the [STR-01 protocol](STR-01.md) with stage `STR-02`.
`--only PersistentStrings` checks impulse continuity, re-excitation,
live layout changes, pedal, 88 keys, reset and audio allocations. Its
timing is a short stress measurement after the attacks, not a deadline
guarantee. Room Key evaluates 24 image paths per active source. With all
88 keys sustained this can exceed the audio deadline on the test machine.
Keep this case in the performance work for STR-04.
The final 64 ms probe took 0.431 times the audio duration with Room Key
off and 1.111 times with it on, with zero tracked audio allocations in both
cases. Timing varied under load. The local suite passed 47 of 48 cases,
with GoldenRender the sole failure against the older files.

The local reference library predates the current source. To isolate changes,
the unmodified engine at 2beb239 was compiled separately and its 66 catalog
renders recorded in a scratch directory. All 66 matched STR-02 with zero
maximum sample difference. The catalog does not exercise restriking a
released string, which is covered by PersistentStrings. To repeat the
comparison without replacing the local library, run the test executable
with `--only GoldenRender --compare-golden <scratch-reference-directory>`.
The 528 isolated-note measurement rows match the STR-01 CSV at its
printed precision. Repeating the MIDI piece tests a different property
because notes can overlap and the same key can be struck before retirement.

## La Valse d'Amélie

| Stage | Attacks | RMS before listening gain (dBFS) | High band (dB) | Listening gain (dB) |
| --- | ---: | ---: | ---: | ---: |
| STR-01 | 1147 | −41.240206 | −41.574391 | +22.271 |
| STR-02 | 1147 | −41.046904 | −41.745457 | +22.181 |

Both 48 kHz stereo WAVs contain 6,661,120 frames. The largest squared
difference over five-second windows starting at integer seconds, after
compensating for the reported gains, occurs at 57–62 s. This identifies
a useful listening passage, not a perceptual quality score. The source MIDI
has no CC64 events. The pedal is tested independently.
