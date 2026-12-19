# Sitar meend | Pitch wheel

Select a String with Keytrack enabled and the **Sitar** string set. Pushing the
MIDI pitch wheel up pulls the played wire sideways along its parda (fret), as in a
*meend*. The note bends up the way a sitar does. The bend starts slowly and
accelerates, and the wheel's top is the largest pull a player can make on that
note. Pulling the wheel down does nothing: a sitar string can only be pulled.
To play a descending meend, push the wheel up before the note, then let it
return.

The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is. A released note keeps the pull it had, so its release never bends, even with no loss and no damper. Sequencer notes are not pulled.

Only a module set to Sitar responds. The tarab (sympathetic wires) are never
pulled. They keep their tuning and answer the bent note as it passes their
pitches. A note that sounds on an open string has no parda under it and does
not bend.

## Model

The parda shortens the wire to a speaking length *L* (parda to bridge). The
rest of the wire, *B*, lies between the nut and the parda. Pulling the wire
sideways by *d* at the parda slants both segments. The wire slides over the
parda and the nut, so the tension stays uniform along the whole wire:

- elongation: ΔL = √(L² + d²) − L + √(B² + d²) − B
- tension (Hooke): T = T₀ (1 + (EA / T₀) · ΔL / (L + B))
- played frequency: f / f₀ = √(T / T₀) · L / √(L² + d²)
- lateral force held by the finger: F = T (d / √(L² + d²) + d / √(B² + d²))

*T₀*, *EA / T₀*, *L* and *B* come from each note's GRM network
(`MeendSolver::fretted`). The network uses the wire gauges, materials and
speaking length already used for the sitar (STR-11A), and the open tuning. The
parda stops the wire at the open string's tension. The pitch bend changes the
tension and the slanted speaking length after the note has picked its wire and
parda (`NoteScaling::pulled`). It never selects another note or wire.

## Limits of the pull

Two limits apply, and the first one reached sets the wheel's top for each note:

1. **The parda's end.** Replacement sets of 20 sitar frets are sold at 90 to
   98 mm across the neck ([Vadyam, 9 cm](https://www.amazon.com/Sitar-Frets-pieces-length-thickness/dp/B0826PZPDV),
   [98 mm set](https://www.amazon.com/Sitar-Parda-pieces-length-thickness/dp/B09Q22S7QY),
   [Terrapin Trading, 92 mm](https://terrapintrading.co.uk/product/full-set-20-brass-sitar-frets-indian-instrument-repair-spares-92mm/)).
   Monolith takes the shorter, 90 mm. It assumes that the wire starts at the
   middle of the fret, which leaves 45 mm of travel. These are retail figures,
   not measurements of one instrument.
2. **The finger's force.** A meend raises the main string by up to a fifth
   ([Weisser & Demoucron, POMA](https://dipot.ulb.ac.be/dspace/bitstream/2013/336895/3/Weisser-Demoucron_POMA.pdf)).
   The host of the paper did not answer on 19/12/2026, and the passage still
   has to be checked in the full text. Players report 5 to 6 scale steps on good
   instruments
   ([Indian Music Forum](https://chandrakantha.com/archives/2/0229.html)), and
   [Wikipedia](https://en.wikipedia.com/wiki/Sitar) mentions about seven
   semitones on the main string. The GRM identifies the finger force from the
   fifth: it is the smallest lateral force that plays a fifth on any of the 20
   pardas of the main string. That force then limits every other note.

With the current wires, the identified force is **40.8 N**. The easiest parda
is the fifth of the main string (G3 wire, steel 0.30 mm, 70.6 N), where the
45 mm travel reaches 7.1 semitones. Near the nut, the short segment *B* would
let 45 mm reach 14 semitones. The force needed there is much larger, and the
finger stops at 4.5 semitones.

| Main string | Parda reach (45 mm) | With the finger force |
| --- | --- | --- |
| Parda 1 | 13.9 st | 4.49 st |
| Parda 5 | 7.1 st | 7.02 st |
| Parda 12 | 5.8 st | 5.81 st |
| Parda 20 | 6.3 st | 6.33 st |

The bronze bass wires use the cast bell bronze of `MaterialLibrary` (E 100 GPa)
until a measured wire alloy is available. Their reach follows from the same
force.

## Not modelled yet

- The rubbing of the wire on the parda during the pull. It will be added in a
  separate step, with sourced friction data (see `TO-DO.md`).
- Friction at the finger and on the parda, which would make the tension
  differ between the two segments.
- A smaller pull near the nut where the hand has less room.

## Verification

`MeendTest` checks:

- Hooke's law at a small pull, a monotonic pull, and the observed fifth at the easiest parda.
- Laws on stopped sitar notes only.
- The wheel in the engine: +7.018 semitones measured against +7.020 from the law at MIDI 60. Wheel down gives 0, and a guitar module is not affected.
- Bit-identical output on an open string with the tarab ringing.
- Only held notes follow the wheel, and a released note keeps its pull.
- A live pull settling at +6.99 semitones and returning within 2 cents.
- No allocation on the audio thread.
