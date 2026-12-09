# GRM Monolith 0.5.0: patterns with their own sound, a real room, and knobs that say what they do

A whole live set in one instance: 64 patterns, launched from the keys at the bar line, each with its own
sound. The room becomes a real room, with walls, floor and ceiling of real materials and every module at its
own distance. The shaker no longer crackles. And every knob now tells what it sets on the body and the exciter
you chose, greyed only where it would not be heard.

![GRM Monolith 0.5.0](https://github.com/innermost47/grm-monolith/raw/v0.5.0/docs/screenshot-0.5.0.png)

## Patterns and live sets

- **64 patterns** in four banks (A to D), chosen in the sequencer's header. Right-click a pattern to copy,
  paste, clone it to the next free slot or clear it; a dot marks the patterns in use.
- **MIDI mode** (a switch in the header, automatable): the keys play notes, as before, or they **launch
  patterns** from C1. A held key starts its pattern at the next bar line and stops it when released.
- **A sound per pattern**: each pattern keeps its own sound, saved with the project. Patterns 1 to 3 can play
  one preset and pattern 4 another. In patterns mode, the sound switches exactly at the bar line, solved in
  advance so the change is seamless. In notes mode, editing a pattern brings its sound to the panels.
- Older projects open with their sequence as pattern A1.

## Presets

- The save menu now **saves over** the current preset, **saves as**, **renames** and **deletes** (to the
  recycle bin). A preset is a sound: loading one never changes the MIDI mode.

## Sound

- **A physical room**: pick the material of the walls, the floor and the ceiling (19 measured materials,
  from concrete and marble to curtains and acoustic panels) and how furnished the room is. Its reverberation
  follows Sabine's law and the absorption of the air, band by band, with a much denser tail (16 delay lines
  instead of 4) and no metallic grain. The room is linear and neutral: it colours nothing it should not.
- **Distance** per module (in the mixer): its direct sound arrives later and darker through the air, with
  first and second early reflections from the walls. Pans now start centred.
- **Shaker**: the grains keep hitting while a shake fades, only softer, as in Perry Cook's model of a
  maraca: no more "crrr crrr". Its Grains knob goes from 4 seeds to the 512 beads of a cabasa.
- **Beating** no longer splits the modes of tubes and of the vocal tract: a column of air has no mode pairs
  to beat.

## Knobs that say what they do

- Knobs are named for the exciter: a bow's **Pressure** and **Bow Speed**, a flute's **Breath** and
  **Overblow**, a reed's **Embouchure**, a voice's **Pressed** phonation, a shaker's **Shake** and
  **Grains**; the excitation point becomes a **Pluck, Bow, Drive or Hit Point**.
- A knob is greyed only where turning it is not heard on the current body and exciter. Every knob was measured
  on every body and exciter, and the test suite keeps it that way. **Size** is active again under keytrack: it
  sets the scale of the whole instrument.
- The LFO targets carry the names and icons of the knobs they move (21 new icons), in the plugin and in the
  host's automation list, and a target that would not be heard is greyed.

## Standalone

- The **space bar** plays and stops the sequencer (inside a DAW it stays the host's).

## Good to know

- Presets made before 0.5.0 load as before. Sounds using a room, the shaker or Beating on a tube sound
  different: the room is now physical and was recalibrated.
- macOS builds are not notarised: the first time, right-click the plugin or the app and choose Open, or allow
  it in System Settings > Privacy & Security.
