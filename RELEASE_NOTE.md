# GRM Monolith 0.6.4 — Players with lungs, lips and hands

This release gives the instruments someone to play them. A person breathes,
sings, buzzes their lips or strikes with a hand, and the sound comes from
that person and the instrument acting on each other. No samples are played
back. The factory library grows from 4 sounds to 30.

Start with **Factory / Didgeridoo**. Hold a low C, turn **Tongue** and
**Height** on the **Mouth** page, then switch **Toot** on and off.

![A sitar phrase over a tabla pattern](https://github.com/innermost47/grm-monolith/raw/v0.6.4/docs/screenshot-0.6.4.png)

## A didgeridoo from the lungs to the bell

- Two lips buzz between the air of the mouth and the air of the tube. The
  highs, the changes of colour and the toots all come from that.
- **P** shuts the lips. The pressure builds up, then bursts into the tube
  when you let go. Draw it in a phrase to play rhythms.
- **Call** sings over the drone. **Pitch** now goes up to four octaves
  above it, for dingo howls and barks.

## Singers

- **Man Singer**, **Woman Singer** and **Children Choir** have lungs, vocal
  folds and a mouth. **Jaw**, **Tongue**, **Height**, **Lips**, **Larynx**
  and **Velum** shape the vowel, and each one can follow an LFO or a phrase.
- Solo singers and choirs slide into a note, drift around it and take a
  vibrato once it is settled.
- **Mongolian Throat** and **Kargyraa** add the folds that throat singers
  bring together.

## Breath

Whoever blows or sings now runs on real lungs, and playing louder spends
more air. Choose **Endless breath**, **Runs out of breath** or **Circular
breathing**, which follows the tempo and lets you hear the sniffs. No two
breaths are alike.

## New instruments

- **Hand drums:** tabla, djembe, darbouka and daf, with one stroke per key.
  A palm, flat fingers or fingertips strike them, and the drum view lights
  up the stroke you play.
- **Small bells:** tambourine, sleigh bells, ghungroo and manjira. Shake
  them on the tempo, or once per note.
- **Flutes:** bansuri, shakuhachi, ney, quena, xiao, pan flute, Native
  American flute, concert flute, alto recorder and dizi with its buzzing
  membrane.
- **Strings:** guzheng and sarod, plus a **Sitar and Tabla** split.

## Phrases and step curves

- Open a track's phrase to draw notes of any length and one curve per knob.
  Zoom, loop, split and duplicate, or pick a ready-made shape such as
  accents, howls or a P on each beat.
- Press **Record** to write the knobs and keys you play while the sequencer
  runs.
- In step mode, click a step's note to draw its velocity and three more
  curves on the knobs of your choice.

## Keyboard and tuning

- Give each module its key range and octave to split or layer the keyboard.
- The pitch wheel bends every module, over a range you choose. The
  modulation wheel adds vibrato. Aftertouch presses harder on held notes.
- Let a module play when its key comes back up, or answer up to 200 ms
  late, by a fixed time or the later the softer.
- Tune each of the twelve notes with the **Tune** strip, up to five commas
  either way.

## Room and modules

- Switch a module or the room off with one click. A module that is off
  keeps its body and knobs.
- Click the **Key Dist** graph to give each module its own distance curve
  and phase.
- In a DAW, each separate output can carry the room.
- One settings button, with the same icon, sits at the top of every module.

## Fixes

- Loading another preset lets the previous notes go in 30 ms. A silent
  instrument uses about a twelfth of the CPU it did. Thanks to the KVR user
  who reported it.
- Turning knobs with the separate outputs open no longer causes load peaks,
  and the room costs less to compute.
- Every knob can learn a MIDI controller.
- A stronger strike is always louder.
- The interface keeps answering clicks when drawing takes long.
- Full screen leaves the Windows taskbar in view.

## Older sounds

Your presets and sessions still open. Vowel, Vowel Amount and Mouth Size
become positions of the tongue, jaw and lips, together with their LFOs.
Sounds that use Lips, a sung vocal tract or a strike will not sound quite
the same as before, and blown sounds now breathe: choose **Endless breath**
to go back. MIDI or host automation of the call's **Pitch** needs a new
range, since the knob now goes higher.

[How the didgeridoo works, with sources](https://github.com/innermost47/grm-monolith/blob/v0.6.4/docs/DIDJ-SOLVED.md)
