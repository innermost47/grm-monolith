# GRM Monolith 0.6.3 — Sitar, tanpura and live sequencing

Choose **Factory / Sitar** and play a melody on the keyboard. Start the
transport to bring in the four-string tanpura. The keyboard plays the
sitar on Alpha. Gamma plucks its own strings, so playing a chord leaves
the drone's timing intact.

![GRM Monolith with a 6/8 pattern](https://github.com/innermost47/grm-monolith/raw/v0.6.3/docs/screenshot-0.6.3.png)

## Four sounds by Anthony Charretier

**Piano**, **Sitar**, **Voice Organ** and **Didgeridoo** are built into
the instrument. Each sound opens as an editable physical model. Choose
**Save As** to keep a variation. The factory originals are read-only,
and existing user presets keep their names and files.

## Play the strings

- Press MIDI 60, 64 and 67 together. Release 67 and then 64 to hear a
  pre-bent sitar string descend in stages. Let the keyboard gesture
  determine the bend time or set it manually.
- Add chikari rhythm strings, pick individual tarab strings or sweep
  them in either direction. The diagram and MIDI assignments are in
  the instrument. Unassigned keys in the reserved ranges stay silent.
- Adjust the jawari thread for the tanpura. Its two middle strings
  share a pitch and ring independently. Auto tanpura follows Play and
  Stop with a three-second cycle based on measured plucking intervals.

## Arrange a live set

- Use **KB** and **SQ** on each module to separate keyboard parts
  from sequenced parts or layer both.
- A new pattern inherits the previous meter, triplet setting and
  standalone tempo. Set a different meter or BPM for the next section.
  In a DAW, **Auto** follows the host signature and the host controls tempo.
- Queue Play or Stop on an individual track for the next bar. Gold
  indicates a pending change. Click again to cancel.
- Shift-click a step number to sustain a note across the loop. Try this
  with Didgeridoo. Click **T** on a synced LFO for triplet modulation.

## Window and compatibility

The standalone app remembers its window size and full-screen state.
On Windows the layout scales with display settings and keeps the
sequencer clear of the taskbar. Existing presets keep their MIDI mode
and original LFO division indices.

[Playing techniques](https://github.com/innermost47/grm-monolith/blob/v0.6.3/docs/SITAR-MEEND.md#keyboard-voicing) · [Tanpura timing and sources](https://github.com/innermost47/grm-monolith/blob/v0.6.3/docs/ROUTE.md)
