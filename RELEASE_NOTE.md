# GRM Monolith 0.5.3 — Lips, eight LFOs per module and keyboard distance

## Play a vowel with the breath

Choose **Lips** on a closed tube or cone and hold a low note. Adjust **Tension** until the drone settles. Sweep **Vowel** and set **Amount** to control how strongly the shape of the mouth colours the breath. **Call** brings in the sung voice, and **Pitch** sets its interval above or below the drone. **Toot** changes register and **Nose** simulates a breath.

Lips works across the instrument’s bodies. Older Reed presets keep their original excitation model.

## Chain up to eight LFOs per module

- Edit one oscillator at a time with tabs 1–8. All 32 oscillators can run together.
- Choose **Chaos** for stepped sample and hold or **Smooth S&H** for curved transitions.
- Try LFO 2 on **Vowel**, LFO 3 on **D2** and LFO 4 on **R3**. The fourth LFO changes the speed of the third, which changes the depth of the second. With Sync enabled, speed modulation steps through rhythmic divisions.
- Each target accepts one source. The editor blocks feedback loops and greys out occupied targets. Select **Body → None** to free a target.
- Modulation now follows held notes and attacks more consistently. Disabled controls no longer show moving modulation rings.

## Place notes in the room

**Key Dist** gives each module a region of the keyboard where it sounds closest. **Depth** sets the distance contrast and **Phase** moves the four curves together across MIDI notes 0–127. The graph shows where active notes sit. Turning Key Dist off restores manual distances.

## Keep MIDI loops in time

With **Live** off, a DAW could repeat step 1 and skip step 16 when a MIDI launch landed one sample after the grid. The sequencer now handles that timing difference even across audio blocks. Releasing and pressing the key still restarts the pattern. Live launches remain queued for the next measure.

## Save and undo

Sessions restore the selected preset along with its sound. Standalone marks unsaved edits with an asterisk and asks what to do on close. Ctrl+S saves an edited user preset or opens Save As. In a DAW, Ctrl+S stays with the host and the disk menu handles preset writes.

Use Ctrl+Z to undo and Ctrl+Y or Ctrl+Shift+Z to redo edits to sounds, patterns and MIDI mappings. On macOS, use Command instead of Ctrl.

![GRM Monolith 0.5.3](https://github.com/innermost47/grm-monolith/raw/v0.5.3/docs/screenshot-0.5.3.png)
