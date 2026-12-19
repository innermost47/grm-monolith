# GRM Monolith 0.6.1 — Bend the sitar, sing an overtone

## Meend on the sitar

Choose **String**, **Keytrack** and the **Sitar** string set, then push the MIDI **pitch wheel** up. The played string is pulled sideways along its parda, as in a meend. The note rises slowly, then faster, up to the largest pull a player can make on that note: the end of the parda, or the force of a finger identified from the observed fifth on the main string.

- Pulling the wheel down does nothing. To play a descending meend, push the wheel up before the note and let it return.
- The wheel moves only the keys you are holding. A released note, with or without the sustain pedal, keeps its pitch, even with no loss and no damper. Sequencer notes are not pulled.
- Open strings and the sympathetic strings are never pulled. They keep their tuning and answer the bent note as it passes their pitches.
- Other string sets ignore the wheel.

## A voice that sings without breath

The **Voice** exciter has a new **Voice** button on the module.

- **Choir**, **Solo** and **Overtone** styles. The breath level is solved from a target harmonics-to-noise ratio, so a pad no longer carries a fixed hiss. **Legacy (0.6.0)** keeps the earlier choir.
- On a **Vocal Tract**, the new continuous **Harmonic** knob next to **Vowel** moves the formants onto a harmonic of the held note, as in overtone singing. Try an A at 110 Hz with a 0.17 m tract. Glide between harmonics, or give it to an LFO.
- Sounds saved before 0.6.1 keep their former voice and their LFO routing.

## Under the hood

- The editor tests deliver pending messages correctly after a change, so the new controls are covered end to end.

![GRM Monolith 0.6.1](https://github.com/innermost47/grm-monolith/raw/v0.6.1/docs/screenshot-0.5.3.png)
