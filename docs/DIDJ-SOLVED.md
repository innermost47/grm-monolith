# DIDJ-SOLVED: a didgeridoo born of lips, mouth and bore

The drone used to add a profile of harmonics taken from a recording. That profile is gone. Everything heard now comes from
a person sealed on a tube.

## The chain

| Part | Model | Source |
|---|---|---|
| Lungs, chest, nose | `Lungs`, `Nose`, shared with singers and flutes | see BREATH-SYNC |
| Throat | vocal folds left ajar, or singing for a call | Tarnopolsky et al., JASA 119 (2006) |
| Mouth | the measured vocal tract of the singers, sealed at the lips | Story, JASA 123 (2008) |
| Lips | cushions of three masses that shut on each other, `Embouchure` | sizes and damping are estimates (`LipAnatomy.hpp`) |
| Ear | tightens the lips until the pressure of the bore keeps the note | estimate |
| Bore | 128 modes, losses of the walls and of the open end | Levine & Schwinger (1948), Fletcher & Rossing |

## What it took

- The ear listens to the pressure of the bore, not to the lips: they can meet twice in one period.
- Lips are flesh. With the damping of vocal folds they sang near 200 to 250 Hz, a resonance of the closed mouth, whatever
  the note.
- A toot is played as on a trumpet: about three times the pressure, lips tight and small, little air.
- A P shuts the lips while the belly pushes: the cheeks swell, and the pressure they hold bursts into the bore through lips
  flung open. The cheeks empty at once, the belly lets go over 150 ms: the drone stays strong, then comes back to itself.
- When the walls of the bore move (Size, Bore Radius), its air keeps its velocity, so nothing jumps at the lips or at the bell.
- A cone under lips uses the modes of a cone closed at its narrow end, with their own weights. The other exciters keep the
  former weights, so existing sounds do not change.
- Lips do not buzz into a bore narrower than a trumpet's (radius 5.8 mm).

## Measures (factory Didgeridoo, dry)

| | |
|---|---|
| Pitch, keys 28 to 72 | within 17 cents |
| Soft to loud | +7.9 dB |
| Tongue raised to the front, 1.6 to 4 kHz | +20.7 dB, while the note sounds as well |
| Toot over the drone, five mouths | 21 to 56 dB |
| P, against the drone | -14 to -32 dB shut, +10 to +21 dB as it bursts, +23 to +25 dB of puff (0.6 to 5 kHz) |
| Call, between the partials of the drone | +53 dB |
| Howl two to three and a half octaves over the drone, 300 to 1600 Hz | +25 dB |

## Known limits

- A wide cone held on its lowest keys can settle on its second resonance.
- A front vowel (tongue high and forward) plays the lowest keys flat, by up to a semitone at key 28.

Test: `DidjeridooTest`.
