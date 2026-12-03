# GRM Monolith 0.4.0: acid slides, and a body for every note

Acid bass lines with no oscillator: a step of the sequencer can now slide into the next one, as on a TB-303,
and the body that sounds glides there by changing shape. Keytrack now asks the GRM network which real body
would play each note. And the plugin no longer falls silent when a setting is pushed to its limit.

![GRM Monolith 0.4.0](https://github.com/innermost47/grm-monolith/raw/v0.4.0/docs/screenshot-0.4.0.png)

## Sequencer

- **Slide**: click a lit step again and it slides into the next one (a third click clears it). A bar under
  the two steps shows the tie. The note is not released and not struck again: the body keeps ringing, its
  exciter keeps driving it, and its pitch glides to the next note with the TB-303's fixed time (a 22 ms
  time constant, about 60 ms to get there, whatever the interval). On the way the body really changes:
  a string gets shorter like under a bottleneck, a membrane tighter like a talking drum. Try a bowed string
  or a reed on a closed tube, a few slides, and the random button.
- **Transpose** a whole track with the new - and + buttons in its header (hold Shift for an octave). A
  transposition that would push a note out of range is refused, so the melody is never squashed.
- **Note picker**: the long note menu becomes a compact grid, one row per octave, that opens inside the
  plugin window. In a DAW that scales the plugin (Bitwig on a high-DPI screen), it is no longer cut or tiny.
- Random patterns tie about one step in five.
- Slides are saved with the project; older projects open without them.

## Sound

- **Keytrack by the GRM network**: with Keytrack on, each note used to shrink or stretch the body until it
  played the note (a C4 steel drum head was about 1 cm wide and moved almost no air). Now, for every
  semitone, the GRM network finds the plausible body that plays it, the way real instrument families do it:
  timpani, marimba bars, piano strings, bells, flutes and organ pipes, saxophones, each with its measured
  scaling and spread. The note is always exact; the body around it is believable (the same C4 head: 11 cm).
- **Reed / Lips** no longer runs away on a heavily damped body: pushing Loss up on a reed used to silence
  the whole plugin.
- **Safety net**: if a module ever runs away, it alone is silenced and the others keep playing at their
  level; a broken value can no longer leave the plugin mute.
- **Loud strikes ring on**: a body struck at full force and hardness with minimum loss now rings as it
  should. Before, its attack was clipped.

## Interface

- **Meters**: each module's meter now shows the level it brings to the output, like its own output does,
  instead of sitting in the red.

## Platforms

- Windows, macOS (VST3 and AU, Intel and Apple silicon) and Linux, as for 0.3.0.

## Good to know

- Keytracked bodies sound different from 0.3.0 at the same settings: their size, thickness and tension now
  follow their instrument family.
- macOS builds are not notarised: the first time, right-click the plugin or the app and choose Open, or allow
  it in System Settings > Privacy & Security.
