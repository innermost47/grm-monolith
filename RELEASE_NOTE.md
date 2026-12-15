# GRM Monolith 0.5.1: shared patterns, expressive keys, and sympathetic modules

Patterns can now share one evolving preset: edits are shared as they happen, and saving from any pattern writes
that shared state. Short patterns can be relaunched anywhere in a bar, LFOs can lock to tempo, and held notes
ring more naturally. Each module can also be left to respond sympathetically without being played directly
from the keyboard.

## Patterns and transport

- **A live sound shared by patterns**: patterns using the same preset share edits immediately, before saving.
  Saving from any of those patterns writes the shared state back to the preset for all of them. Selecting a
  pattern updates its sound in the panels and preset list without changing the engine sound of the pattern
  currently playing in the DAW.
- **Launch from anywhere in the bar**: in pattern-launch mode, a key can relaunch a sequence from any point in
  the measure. Patterns shorter than a bar no longer have to wait for the next bar line.
- The playhead is hidden in **Keys play notes** mode and shown for launched patterns.
- **Host status follows the DAW transport**: the Host Playing indicator no longer depends on whether a
  sequencer note is sounding. It stays steady across clip-loop boundaries and clears when the DAW stops, even
  between notes.

## Keyboard, modules, and stereo

- Each module has a **Keyboard** switch. Turn it off to leave the module as a sympathetic resonator; sequencer
  triggering remains independent. The module's LFO is disabled too, its selected target stays visible but
  inactive, and its modulation ring disappears from the target knob.
- **Key Spread** is now a signed control on each module in Resonance, defaulting to **+15%**. It moves low
  notes left and high notes right, works for keyboard and sequencer notes, and can be reversed with a negative
  value. It does not pan the room.
- The compact **KT** and **KB** labels keep Keytrack and Keyboard switches aligned on one row.

## LFOs and controls

- Optional **BPM sync** for each LFO. With sync off, the rate remains in hertz; with sync on, choose a stepped
  division from **8 bars to 1/32**. The rate knob has tick marks, the current rate or division appears above it,
  and sync uses the same lever switch as the module controls.
- **Tune** knobs mark octaves and label them 0, ±1 and ±2. They snap to each octave with a firm detent that
  stops the knob until the next drag, with a little more space around the labels.

## Sound and dynamics

- **Longer, natural releases**: released strings continue to ring with the damper at 0, and the sustain pedal
  can hold their tails naturally.
- **Velocity shapes each note's excitation**: keyboard velocity affects the hardness and response of the
  selected exciter. The hardness contribution stays within the knob's setting, and each note keeps its own
  velocity so a new attack does not reshape notes already ringing.
- **Compression across the voice and output**: each voice has its own compressor before the final output
  stage. A new note no longer ducks the high harmonics of previously held notes, while the final stage still
  controls the overall output.

## Reliability

- Closing the processor clears voices, the sequencer, compressors, room and output state before another DAW
  session opens, preventing lingering long notes from taking down Bitwig's audio engine.
- MIDI Learn now reserves **256 parameter slots** for the current 145-parameter registry, avoiding the Debug
  startup assertion and keeping the newly added parameters available for MIDI mapping.

## Good to know

- The new per-module Key Spread starts at +15%. Existing LFOs retain their free-running rate unless BPM sync
  is enabled.
