<img src="assets/app/icon.png" width="96" alt="The icon of GRMi Monolith: a ring inlaid like a plate that sounds, and the bar that turns round it">

# GRMi Monolith

**Powered by Global Relational Model**

*GRMi: Global Relational Model, with the i of innermost47. No tie with the Groupe de Recherches Musicales: any resemblance is purely acousmatic.*

**An ensemble of physical instruments that listens to whoever plays.** GRMi Monolith began as a synthesizer. It is now a place to play,
write, perform and record music, where every sound comes from matter and from a gesture. No samples are required.

* **Instruments made of matter.** Four bodies at once, struck, plucked, bowed, blown, shaken or sung, that ring together in one room: strings, bars, heads, bells, plates, tubes, a vocal tract. Each obeys its own laws, and a GRM network solves its fundamental, its impedance and how much energy it shares with the others. Hands, bows, lungs, mouths and vocal folds are modelled too.
* **An ensemble that listens.** With [Feel](#sequencer), the tracks follow the artist, on the keys, on a guitar or in front of a microphone: they grow with the phrase, keep its momentum, take up its rhythm, answer it when it stops, then settle.
* **Music written by hand.** Four tracks, 64 scenes, steps, and four rolls: piano, drone, strings, and Paint, where a melody is drawn with a brush and can move like a snake. The dice find ideas in the key of the piece and leave room for what already plays.
* **From the first idea to the take.** Live instruments and voices come in through four audio inputs and share the room. The Standalone keeps projects, plays in time with others through Ableton Link and MIDI clock, [records the master and edits the take](#recording-and-editing-a-take).

Start with Piano, Sitar, Tabla, Didgeridoo or Man Singer, open one of the [songs to begin with](#songs-to-begin-with), or build an instrument from scratch.

For Windows, macOS and Linux: Standalone, VST3, CLAP, AU (macOS) and LV2 (Linux). Built on [cppgrm](https://github.com/innermost47/cppgrm) and [JUCE](https://juce.com).

Free software under the AGPL-3.0.

![GRMi Monolith playing a sitar phrase over a tabla pattern](docs/screenshot-0.6.4.png)

## User Guide

[https://lab.anthony-charretier.fr/en/instruments/grm-monolith/docs/](https://lab.anthony-charretier.fr/en/instruments/grm-monolith/docs/)

## Recent releases

### [0.6.4](https://github.com/innermost47/grm-monolith/releases/tag/v0.6.4)

- Hear the player: the [didgeridoo](docs/DIDJ-SOLVED.md) and the singers have lungs, a mouth with six organs, and lips or vocal folds that act on the air around them. **P** bursts the lips open and **Call** howls up to four octaves above the drone.
- Let players [breathe](#breath): every wind instrument and singer spends its air, stops for a breath or breathes in time with the tempo.
- Play 26 new [factory sounds](#sounds-templates-and-projects): hand drums struck by a hand with one stroke per key, small bells, ten flutes, guzheng, sarod, singers and throat singing.
- Draw or record **phrases** with notes of any length and one curve per knob, start from ready-made shapes, and add three **step curves** to each track.
- Split or layer the keyboard with a key range and an octave per module. The pitch wheel, the modulation wheel and aftertouch work on every module that holds a note.
- Let a module play when its key comes back up (**On release** in its settings): the speed of the lift sets the stroke. Or delay its answer by up to 200 ms, by a fixed time or the later the softer.
- Tune each of the twelve notes with the **Tune** strip, up to five commas either way (a comma is a 53rd of an octave, 22.6 cents). Held notes, the sequencer and the sympathetic strings follow.
- Switch a module or the **Room** off. Click the **Key Dist** graph to give each module its own distance curve and phase, and use the **Dry** / **Room** button of a mixer strip to let its separate output carry the room.
- A preset change releases the previous notes at once, a silent instrument rests, and every knob can learn a MIDI controller.
- Older sounds are converted. Those that use Lips, a sung vocal tract or a strike change on purpose.

### 0.6.3

- Start with four [factory presets](#sounds-templates-and-projects) by Anthony Charretier. Save one to make a personal version.
- Play a sitar with pre-bent attacks, keyboard meend, open-string ornaments, chikari rhythm strings and tarab sweeps. [Keyboard gestures](docs/SITAR-MEEND.md#keyboard-voicing) · [Chikari](docs/SITAR-01.md) · [Tarab](docs/SYM-RAGA.md)
- Let a four-string tanpura play a repeating drone. Its jawari thread and automatic strokes are adjustable independently of the melody. [Bridge model](docs/STR-11B.md) · [Timing study](docs/ROUTE.md)
- Route keyboard and sequencer input separately. Set meter, triplets and standalone tempo per pattern, queue individual tracks and hold drones across loops. Synchronized LFOs support triplets too.
- The standalone window remembers its size and full-screen state. The interface scales with Windows display settings.

### 0.6.2

- Select **Pluck**, then open the **Pluck** button to choose a finger pad, fingernail, steel mizrab, nylon pick, glass blade, brass blade or Mylar ribbon. Each tool works on any body. **Classic** keeps the original pluck.
- Adjust a pick's **Free length** to change its elastic release. On strings, change **Contact width** to soften the upper partials. The GRM solves tip stiffness, inertia and release time from the selected design.
- The **String** row replaces Snares on keytracked strings. **Jawari** adjusts the curved bridge from flat to steep, with the original geometry at 1×. Select Sitar or a bridge with jawari under **Body**. With Lips, use the String tab in the lower row.
- Existing sounds retain their pluck and jawari settings. The finger and pick designs, assumptions and sources are documented in [PLUCK](docs/PLUCK.md) and [STR-11B](docs/STR-11B.md).


### 0.6.1

- Bend sitar notes with the **MIDI pitch wheel**: pushing it up pulls the played string sideways along its parda, the way a meend does. The note rises slowly then faster, up to the largest pull a player can make on that note. The wheel only moves the keys you are holding: a released note keeps its pitch. Open strings and sympathetic strings are never pulled.
- Sing without breath: the **Voice** exciter now has a Choir, a Solo and an **Overtone** style, a solved aspiration level, and a continuous **Harmonic** knob beside **Vowel** that picks which harmonic of a held note the vocal tract rings on. Sounds saved before keep their former voice.
- **Harmonic** is an LFO target. Older sounds keep their LFO-to-LFO routing.

### 0.6.0

- Play a **piano built from its wires**: 88 keys with one to three coupled wires, a shared ribbed soundboard, a felt hammer, partial dampers with a continuous pedal and sympathetic strings. The lid, the player's side and a soundboard solo are in **Strings**. Its strings also go on another body, or in another matter.
- Pick a **String Set** (classical guitar, violin, wire harp or sitar) with its published tensions and lengths. Notes choose their string and fingering, or fix a **String Number**.
- Choose a **String Bridge**: guitar, sitar jawari or both. The jawari contact is one-sided and never adds energy.
- The safety net isolates a body with negative loss before the bridge spreads it.

### 0.5.3

- Play **Lips** on any body. Shape the breath into vowels, sing over a drone and switch registers.
- Chain **eight LFOs per module**. Modulate the speed or depth of another LFO and choose between stepped and smooth sample and hold.
- Place notes in the room by pitch with **Key Dist**, **Depth** and **Phase**.
- Undo and redo edits across sounds, patterns and MIDI mappings. In a DAW, the host keeps its Save shortcut.
- MIDI pattern loops stay on the beat when a DAW rounds a launch note one sample past the grid.

### 0.5.2

- **Live pattern launch** queues the selected pattern until the next measure while playing. Its border blinks gold while pending; click it again to cancel. When stopped, pattern changes are immediate.
- Each step has three vertical bars for velocity, the exciter's drive point and its hardness control; the last two labels adapt to the selected exciter, with full names available on hover. Previously, only velocity was editable per step. Right-click the drive-point lane to restore the module setting or the hardness lane to restore velocity-shaped hardness.
- The sequencer's step and note cells are slightly shorter to leave more room beneath them.
- The four Snare controls fit on one row, keeping **Level** visible.

### 0.5.1

- Patterns that use the same preset share edits immediately, including unsaved edits. Saving from any of them updates that preset for every linked pattern. Selecting a pattern updates the interface and preset list without changing the sound of the pattern currently playing in the DAW.
- Pattern launch can retrigger from anywhere in a measure, including for patterns shorter than one bar.
- The sequencer playhead is hidden in **Keys play notes** mode. In a DAW, the **Host Playing** indicator follows the transport, including loop boundaries and stops between notes.
- Each module has a **Sequencer** switch. Off, or with its track stopped, nothing that is written in its roll or its steps reaches the sound: not a note, not a curve, not a breath. The keys play it alone; with **Keys sing the words** they still sing the text of its Voice roll, and without it they only give the pitch. A syllable is said whole, however short its note: what is left of it is hurried when the next one comes, which stays clear and on time.
- Each module has a **Keyboard** switch for keyboard mode. A module with Keyboard off can resonate sympathetically; its LFO, selected target and modulation ring are disabled while off, while sequencer triggering remains independent.
- Each module has a signed **Key Spread** control, initially set to +15%, for stereo placement by note. It works with keyboard and sequencer notes, can be reversed independently per module, and does not affect the room.
- LFOs can optionally sync to the BPM, with divisions from 8 bars to 1/32; with sync off, the rate remains in hertz. The speed knob has tick marks and displays its current rate or division above it. Tune controls show octave labels (0, ±1, ±2) and have firm detents at each octave. Compact **KT** and **KB** labels keep the Keytrack and Keyboard switches aligned on one row.
- Keyboard velocity shapes each note's exciter hardness and response without changing notes already ringing; the velocity contribution stays within the module's Hardness setting.
- Released strings ring more naturally with the damper open, and the sustain pedal can hold their decay. Per-voice compression reduces new notes' effect on the high harmonics of notes already sounding.
- Closing the processor clears active audio state before another DAW session opens. MIDI Learn reserves 256 parameter slots for the current 145-parameter registry.

## Video demo 

[![GRMi Monolith VST - 0.6.3 factory presets video demo](https://img.youtube.com/vi/Swc7jrR1aAU/maxresdefault.jpg)](https://www.youtube.com/watch?v=Swc7jrR1aAU)

## The GRM Family

* **[grm-core](https://github.com/innermost47/grm-core)**: the Global Relational Model and the research behind it.
* **[cppgrm](https://github.com/innermost47/cppgrm)**: the relational solver engine, one single C++17 header with no dependencies.
* **[pygrm](https://pypi.org/project/pygrm/)**: the same engine as a Python package for prototyping physical networks.
* **[GRM Guitar](https://github.com/innermost47/grm-guitar-vst)**: a physically modeled guitar using a split-thread real-time architecture.
* **[GRM Hand Pan](https://github.com/innermost47/grm-hand-pan)**: a physically solved handpan (D Kurd) with its own touch sequencer.

---

## Features

### Bodies

Each of the four modules (`ALPHA`, `BETA`, `GAMMA`, `DELTA`) is one body. Its modes come from the body's own law:

| Body            | Model                                                                                     | Shape knob                                                                                   |
| --------------- | ----------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------- |
| **String**      | Stiff string, `f_n = n f0 sqrt(1 + B n^2)`, `B = pi^3 E d^4 / (64 T L^2)` (Fletcher 1964) | -                                                                                            |
| **Bar**         | Free-free Euler-Bernoulli beam (`beta L` = 4.730, 7.853...)                               | Undercut: free bar to marimba tuning 1:4:10 (Bork 1995)                                      |
| **Membrane**    | Circular membrane, Bessel zeros (Abramowitz & Stegun 9.5)                                 | Dense (Weyl's law `f1 sqrt(k)`, the deep 0.1 sound) / ideal membrane / air-loaded kettledrum |
| **Bell / Disc** | Free circular plate, Chladni's law (Rossing 1982), `lambda^2 = 5.253` (Leissa 1969)       | Flat disc to minor-third church bell partials (Rossing & Perrin 1987)                        |
| **Plate**       | Simply supported Kirchhoff plate (Leissa 1969)                                            | Aspect ratio 1:1 to 1:3                                                                      |
| **Open Tube**   | Air column open at both ends, end corrections (Levine & Schwinger 1948), wall losses      | -                                                                                            |
| **Closed Tube** | Air column closed at the mouthpiece: odd harmonics                                        | -                                                                                            |
| **Cone**        | Truncated cone closed at its narrow end, `tan(kL) = -k x1` (Fletcher 1983)                | Taper: complete cone (all harmonics) to cylinder (odd), didgeridoo in between                |
| **Vocal Tract** | Sung, the air of the throat and mouth solved from measured shapes (Story 2008); other exciters drive the formants of Peterson & Barney (1952) | Sung, the six organs of the mouth, for a man, a woman or a child; otherwise the vowel a - e - i - o - u |

* **Materials** with published density, Young's modulus and Poisson ratio and their spread: steel, brass, bell bronze, aluminium, glass, rosewood, spruce, nylon, Mylar, goatskin (sources in `src/core/bodies/MaterialLibrary.cpp`).
* **Keytrack**: on, the GRM network finds, for every note, the plausible body that plays it, the way a family of real instruments spreads its range over its dimensions (measured scaling: strings, timpani, marimba bars, bells, flutes and organ pipes, saxophones); off, the body plays its own physical pitch from its size, thickness, tension and material (drums, gongs, didgeridoo).
* **Resonance**: strike and listening points on the body's mode shapes, loss (1/Q, up to Q = 2 for a stuffed kick or a muted head) with a brightness slope, and mode doublets (**Beating**) for the split modes of drums and bells or the unison strings of a piano (air columns have no such pairs, so Beating leaves them alone). **Key Spread** independently places low and high notes across the stereo field for each module; its default is +15%, and negative values reverse the direction.

### String bodies

A keytracked **String** can stand on a real body: sitar, tanpura, sarod, guitar or guzheng. The string pushes the bridge, the bridge moves the table over the air of its bowl, and the table sends the sound. The modes of the whole are solved from its sizes, its wood or its skin, never written beforehand. Each string loses what its matter and the air take, and the jawari of a sitar has a stretch of its curve for every fret.

* Picking the strings of an instrument builds all of it: strings as measured, body, plectrum, and the place where it plucks.
* **Every part can come from another instrument**: the strings, their matter (steel, bronze, brass, nylon, gut, silk...), the body, its table (five woods, goatskin or snakeskin), the bridge (sitar, tanpura, sarod, guitar, guzheng, violin or piano) and the gesture. Sitar strings on a guitar, over the bridge of a piano, under a bow: the network solves what it is given.
* **The dice** at the top of a module draw all of these at once. Throw them again, or undo to get the last one back.
* A chosen matter keeps the pull and the mass of each string; its diameter follows. On a body, the bridge brings its own top: pick the sitar's for a jawari.
* **The strings of a piano** go on any body too: load a piano, then pick a guitar, a sitar or a guzheng in its **Body** menu. Its hammers, its dampers and its pedal come along, and so do the strings nobody plays, which answer. A light body gives way under strings this heavy: some notes die at once, and each one is tuned again for the body it stands on. On the bridge of a sitar, every key has a single string, which wraps on the curve. **No body** gives the first piano back exactly. In the list of strings, **Piano** starts a new one, which can be plucked or bowed as well.
* Every size turns afterwards: width, thickness and arch of the table, depth of the bowl, sound hole, bridge and its seat, tension of a skin. Pull them in the drawing too.
* The hand at the top of a drawing, in **Focus**, plays it: a click plucks the string that is touched, at the place where it is touched, a hand drawn across the strings sounds each of them, and a drum answers with the stroke that lands there. Off, the points of the drawing are pulled.
* The drawing shows every string where it lies: the one that sounds moves from its bridge to the finger, and the veins of the wood swing with the modes of the table.
* **String / Body** goes from the string alone, as a pickup hears it, to what the body sends one metre away. **What it sends** draws its answer pitch by pitch, with the partials of your note standing on it.
* The sympathetic and rhythm strings of a sitar or a sarod stand on the same bridge, and come with its strings. The keys below its melody pluck them.

What is solved, the sources and the estimates: [String bodies](docs/STRING-BODIES.md).

### Hand drums

On a **Membrane**, the settings button (the sliders at the top of the module) turns the head into a real hand drum and shows what every key plays.

* **Sixteen pads** (Focus, **Drum**), each with its stroke, its place on the head, its force and its hardness: struck stronger or firmer, a head sounds otherwise, not only louder. Apart from them, **Mix Gain** makes that very same stroke louder or quieter. A stroke that rings keeps the blow it was given: a knob turned meanwhile is for the next one. The same four knobs are in the window of a sequencer step, under its pads: they set the pad, for every step that plays it. There too, a pad lights up when a controller plays it. Pull the mark on the head to move where the hand lands. The map is yours, and saved with the sound. The steps of the sequencer show the first two letters of their stroke.
* **Tabla (dayan)** and **Bayan** carry their black load: the head is heavier at its centre, which makes the dayan's modes harmonic, and the bayan's follow published measurements ([Sathej & Adhikari 2009](https://arxiv.org/abs/0809.1320)). On the bayan's Ge, the heel of the hand presses the head and bends its pitch.
* **Djembe** and **Darbouka** add the air of their shell. Head and air move as one body: wherever the head is struck, the whole drum answers, and a slap leaves the bass ringing. What reaches the ear is the air the whole head pushes, heard from the angle set by **Pickup**.
* **Daf** is a wide goatskin on a frame, which rings long. Its wire rings are the **Frame drum rings** of a **Bell**: they shake once per stroke.
* **Zones** works on any head: the keys go from its centre to its rim, and the black keys mute.

A hand strikes them, not a mallet: a palm, flat fingers or fingertips, each with its mass, its area and flesh as stiff as measured ([Jindrich et al. 2003](https://stacks.cdc.gov/view/cdc/214532)). **Force** is the speed of that hand, so a harder stroke is bigger rather than sharper, and **Hardness** how firm it is. The key being played lights up.

Choosing a drum sets the module's knobs to its dimensions, then every knob still turns. Without **KT** (key tracking) each key is a stroke, the same in every octave, and both hands share one head, so a muted stroke quiets it for as long as the hand stays. With **KT**, the keys play notes with the open stroke, like a set of tuned tablas. **Goatskin** joins the materials.

### Flutes

On an open or closed tube, the **Blow** page of Focus turns the pipe into a flute of the world: concert flute, alto recorder, Native American flute, bansuri, quena, shakuhachi, ney, xiao, pan flute or dizi.

- The keys work like finger holes: the bore stays and the pipe gets shorter. **One pipe a note** gives each note its own, as on a pan flute.
- **Nothing is hidden**: choosing a flute only sets knobs, and each of them is on the page. How far the edge stands from the lips, how thick the jet is and how far off its axis the edge cuts it, how it bites, its noise, its chiff, its attack, and where a film closes a hole. Any flute can be made from any other, or into one that nobody has carved.
- **The breath is alive under the key.** Velocity strikes the note. The modulation wheel then blows harder: the note swells, sharpens a little, and leaps to the next harmonic of its pipe, the octave on an open one, the twelfth on a pan flute. It comes back lower than it left, as on a real flute. A **breath controller** (CC 2) does the same: half of it is the breath the note asks for, less closes the lips, none is silence.
- **The hand has the last word.** The key strikes the note, then the wheel takes it over: brought back down, it calms the note and lets it fall to its register, however hard the key was struck.
- **Finger Slide** is the time the fingers take between two tied notes. At 10 ms, they fall on their keys as on a concert flute ([Almeida et al. 2009](https://arxiv.org/abs/0903.4012)). Longer, they roll off the holes one after the other, as in the *meend* of a bansuri. A tied note is as strong as its own key.
- **Hard Keys Leap** gives that leap to velocity: at 25 %, the hardest quarter of the strokes speaks a register higher, and the others stay low.
- **Lip Opening** makes it louder or softer without a change of register: the lips let more air through, at the same speed. The pitch wheel can hold them instead of bending the note.
- **Vibrato** is in the breath: the pressure swings, at its own rate, and settles in once a note is held.
- **One pipe, no holes** makes a harmonic flute of it, as the fujara of Slovakia or the seljefløyte of Norway: one long pipe that never gets shorter, and each key takes the nearest of its harmonics by the breath alone. An open tube has them all, a closed one has one in two, from an octave lower.
- The air comes first, the note after it: the pressure rises, the jet reaches the edge, and the pipe takes hold of it. **Attack** and **Chiff** shape that moment.
- The **dizi** has its film: a thin membrane over a hole near the mouth, which the air of the pipe shakes. It rings around 4 kHz ([Luan et al. 2024](https://arxiv.org/html/2409.04853v2)) and buzzes more as it is blown harder. Any open flute can have one: **Membrane At** says where.
- **Breath Noise** adds or removes the air around the note, from a clean tone to a windy one.
- **Overblow** past its middle pushes the note towards the octave.

### Reeds

With the **Reed** exciter, a closed tube or a cone becomes a clarinet, a bass clarinet, a duduk, a crumhorn, a tenor saxophone, an oboe, a bassoon or a shehnai. Choose one on the card of the module or on its **Reed** page.

- **The reed has a weight.** It follows the pipe up to its own resonance and no further. Light and stiff, it is bright; wide and slow, it is dark, and it is also the highest note there is: a duduk has no second register ([Maugeais & Dalmont 2024](https://acta-acustica.edpsciences.org/articles/aacus/full_html/2024/01/aacus240044/aacus240044.html)).
- **Nothing is hidden**: **Reed Resonance**, **Reed Ring**, **Reed Opening**, **Reed Air**, **Reed Attack** and **Holes Cutoff** make the instrument, with the length and the bore of its pipe. Any of them can be made from any other.
- **It stays in tune.** A reed pulls the note of its pipe down, more or less along its range. When a knob turns, the pipe is cut again for that reed, note by note, as a maker would.
- **Tied notes an octave apart leap** from one register to the other, as the breath of a player does, through none of the notes in between. Flutes too: the same fingers play a note and its octave ([Almeida, Chow, Smith & Wolfe 2009](https://arxiv.org/abs/0903.4012)).
- **The modulation wheel** or a **breath controller** (CC 2) blows harder, louder and brighter. Set the wheel to **Brightness** and the lips give the reed more room instead: its harmonics stand out, at the same note and nearly the same strength. The Tenor Saxophone preset does. **The pitch wheel** can bite the reed instead of bending the note: **Lip opening**, on the same page.
- **Vibrato** is made by the jaw, and **Finger Slide** by the fingers, as on a flute.
- **Plain reed** is the earlier model: sounds that use it are unchanged.

### Drones

A duduk is not played alone: a second one holds the tonic under it. Any module can be that second player, whether it is blown, bowed or sung. Open its **Drones** page in Focus and switch **Holds the drones** on: it then holds up to four notes, while the melody is played on the other modules.

- Each drone has its **note**, and a **key** of the keyboard that starts it and stops it. That key plays nothing else. It wears the colour of the module, and lights up whole while its drone sounds.
- **They enter** with the playing, whoever plays (hands, tracks or Feel), and leave some seconds after the last note: **Hold on** sets how many. Or they wait for their keys. A drone stopped by its key while the melody goes on stays silent until the next entrance.
- In every piano roll, the rows of the notes they hold are tinted, so that a melody can be written against them. The track of the drones is written like any other: once its pattern has notes and the transport runs, it alone commands them.
- The **Drones** shelf has a duduk with its *dam*, a Highland bagpipe with its tenor and bass drones ([The Met](https://www.metmuseum.org/art/collection/search/501474), [MIMEd](https://collections.ed.ac.uk/mimed/record/50279)), uilleann pipes with three ([Uilleann Obsession](https://uilleannobsession.com/faq.html)), a launeddas, and a shehnai with its *sur*.

### Breath

Whoever blows or sings a module has one pair of lungs, whatever they play: a phrase spends their air, two notes at once spend it faster, and a pause gives it back, as fast as somebody breathes in and no faster. While nobody plays they breathe quietly (1.78 s in, 2.17 s out). The ring on the card of the module always shows it. A choir has one pair for each singer.

**Every key sounds.** A new note cuts the breath its player was taking, whatever air is left: with little of it, the note is weaker, never missing. Short of air, players snatch some between two notes, and in the end of a note that leaves room for it.

The settings button of a blown module, and the **Voice** button of a sung one, choose their **Breathing**:

* **Endless breath** never stops, as the bag of a bagpipe or the bellows of an organ.
* **Runs out of breath** spends the air that really leaves the player, then stops to breathe in. Playing louder shortens the phrase.
* **Circular breathing** keeps the sound going from the cheeks while the nose draws air, in time with the tempo. A singer **breathes in time** instead, between two bars. No two breaths are alike. Stopped, nobody hears the bars: singers breathe when they need to.

### Shaking in time

The **Shake** button of a shaken module sets how often a held note is shaken again: freely, or on quarter notes to thirty-seconds, triplets included. While the transport runs, the shakes land on the beat. **Once per note** plays a single shake per key or step, however long it is held: a stroke and the weaker return of the wrist, a little different each time.

### Pitch and modulation wheels

The **pitch wheel** bends the held notes of every module, two semitones either way at first. The settings button of the module changes the range or switches the bend off. A fretted string gets tighter, a violin or sarod string and a flute get shorter. A sitar and a guzheng keep their own reach, upwards only.

The **modulation wheel** (CC 1) adds a vibrato to the held notes, or blows harder into a [flute](#flutes), unless a knob has learned it.

On the **Lips** exciter, the wheels do what a player does, and the **Lips** page of Focus chooses what. The modulation wheel takes the **tongue** to the front of the mouth, where it opens the highs of a didgeridoo, or gives more **breath**. The pitch wheel **tightens the lips** against a tube that keeps its length: the drone hardly goes up, and sinks by up to a semitone and a half once they are slack. A breath controller blows them.

**Aftertouch**, of the whole keyboard or of one key, presses harder on bowed, blown, sung and shaken notes.

### Playing with the computer keyboard

In the standalone application, the keyboard of the computer is a controller like the others. On the **Keys** page of a module, open **Controllers** and pick **Computer keyboard**. The middle row of letters plays the white keys, the row above it the black ones: `Q S D F…` and `Z E T Y…` on an AZERTY keyboard, `A S D F…` and `W E T Y…` on a QWERTY one. The place of a key counts, not its letter.

The first two keys of the bottom row move it by an octave, the next two play softer or harder. The keyboard drawn at the bottom of the window wears the letters on its keys. The button above it says where they play, turns them off, and chooses the letters printed on the keys.

A view that already uses letters keeps them: the Paint roll and its brushes, the editor of a take, a name being typed. The letters then turn pale, and the button says who has them. In a DAW, the letters belong to the DAW.

### Speaking with the piano

A singer who sings words can be played like a mouth, live, without writing anything. Load **Speaking Voice**, or press **Mouth** beside the drawing of a singer: it then takes the **Singing words** style, the one that has consonants. No key has a language: each one is something a mouth does.

| Keys | What they do |
| ---- | ------------ |
| C1 to B1, white | **Where the mouth shuts**: the lips, the teeth, the ridge behind them, a little further, the palate, the soft palate, the throat. Two neighbours together: between the two. |
| C1 to B1, black | **How**: with the *voice*, by the *nose* (pressed on a vowel, the vowel goes through it too), *narrow* so that the air hisses, by the *sides* of the tongue, *rolled*. Narrow and sides together only come near, without a hiss. |
| C2 to B2, white | **The vowels**, around the mouth: u, o, ɔ, a, ɛ, e, i. The black ones are œ, ø and y. Two together: between the two. |
| C#2, D#2 | **Breath**, a puff after the consonant, and **draw**, a throat that goes down and pulls the air in. |
| C3 and up | **The melody.** With no note, the voice speaks, higher and louder where a key is struck harder: that is how an accent is made. With a note it sings, and a chord is a small choir on the same syllable. |

The consonant starts with its key and lasts as long as it is held; the vowel opens it. Fingers that land one after the other correct the same consonant, and one struck after the vowel ends the word. Hold a note alone and it keeps the last vowel. For a low voice, set **Octave** to -1: the melody goes down, the mouth stays where it is.

The **Mouth** page of Focus shows all of it: a table of every consonant the model can make, from the lips to the vocal folds, and a map of the vowels where any place between two is a vowel too. Click a consonant to hear it, drag over the map to go from one vowel to another. The drawing of the head follows. On the piano, each key wears its name and lights up when it is part of what is being said. With the computer keyboard, these are the same keys.

**The line from note to note.** Whoever sings words leaves a note softly and lands on the next one softly, as muscles do: a long way takes longer, a run is slid through faster, and no voice goes quicker than people were measured to (Xu & Sun, 2002). On the **Voice** page, **Slide** goes from that limit to a long portamento, **Scoop** says how far under its note a firm voice begins, a soft one beginning nearer, and **Vibrato** how wide a held note swings once it has settled. With **Phrasing**, the breath opens and then thins inside each note.

**How words are said.** On the **Words** page of Focus, **Articulation** goes from a mouth that chews its words to one that reaches every place, **Consonant Push** leans the breath on consonants, **p t k Breath** says how long they wait before the voice comes, **Side Air** lets an l go by the two sides of the tongue, **Endings** lets a last p, t or k be heard, and **Teeth** brings the two rows together. **Blend** lets the tongue go to its vowel during the consonant, **Tongue Speed** says how fast a mouth shuts and lets go, **Vowel Room** how open a vowel stays, **b d g Voice** how much the voice goes on behind a shut mouth, **Tongue Tip** and **Groove** where and how an s hisses. **Belly Attack** loads the breath behind a mouth that is shut, as the P of a didgeridoo does, and lets it go at once; **Ready Mouth** takes away the wait between the key and the word, and **Nose Shut** keeps the air of a t, a k or a g from leaking by the nose.

**What a voice is made of.** The **Throat** page of Focus has the colour of the voice: **Larynx Width** and **Throat Width**, **Soft Flesh** from bone to jelly, and **Chest**, what comes out by the ribs. Its vocal folds may be nobody's: one to four pairs side by side, **Pair Spread** apart, lighter or heavier, limp or ringing, soft or hard at the edges. **Tremble** is what nerves do to a note that is held, and **Fold Weight** goes from light vocal folds to heavy ones.

**French and English.** Under the song, **Any letters**, **French** or **English** says how typed words become sounds. French keeps its silent letters silent and lends a consonant to the next word; English knows its commonest words and guesses the others. Words are cut where a syllable is heard, and sounds set by hand stay as they are.

**Tabla syllables.** On the **Words** side of the Voice roll, **Tabla** writes what tabla players say, a stroke a note: dha dhin na tin, ti ra ki ta where the notes run. The cycle follows the bar, and the keys sing it too, a key a stroke.

**From calm to growl.** On a singer who sings words, the **Modulation wheel** set on **Calm to growl** moves the whole body along one road: at the bottom a low, airy, straight voice, then a plain one, then one that pushes, opens its jaw and swings wider, and at the very top the rim of the larynx closes over the folds and growls. How hard a key is struck still gives the breath, so a calm voice can be strong and a stirred one soft. **Feeling** is where the wheel starts from, and where the voice stays without one. On the highest notes, the growl covers the pitch.

**Phrasing** lets the singer's hand beat time: the breath leans on every beat of the bar, most of all on the first, at the tempo and the signature of the song. Where a text or a roll says that a phrase ends, the voice also falls and lets a little air through. At zero, or with the music stopped, nothing is added.

The mode belongs to one module and is saved with it: the others keep their notes. Press **Notes** to turn it off. Ejectives and clicks are not there yet.

**Record what the mouth says.** Press Record while the keys are a mouth: every time it opens is a syllable on a note, in the **Voice roll**, at the height and the strength that were heard. A vowel that slides is one syllable from the first to the last, another note under an open mouth holds the vowel, a mouth that stays shut on a note is hummed, and a consonant with no vowel after it ends the word. A track that had steps or plain notes opens as a Voice roll, its notes kept, and one undo takes the take back. The roll is one singer: of a chord, it writes every note and sings one. Nothing is written on a Paint roll or on locked notes.

### Writing a song

The **Voice roll** of the sequencer writes what a voice sings, in any language, or in none: it only knows the sounds a mouth can make. Load **Singer with Words**, or give any singer the **Singing words** style.

* **The words**: double-click a note, or press Enter, and type its syllable. A **space** goes to the next word on the next note, a **hyphen** keeps the same word going, an **underscore** holds the vowel over one more note. Paste a whole line and it spreads note by note; words that have no note yet wait after the last one, and a new note takes the first of them. A click elsewhere writes a note, as in the piano roll.
* **When it is heard**: the vowel falls on the note and its consonants come just before, as singers do. Notes that touch are sung on one breath, and the voice slides from one to the next. Between notes that do not touch, the word ends and the voice rests.
* **The sounds**: under the notes, every sound of the words where it is heard. Letters are only a first reading, with dots under the word until a sound is chosen by hand. Click a sound, then another consonant in the table or another place on the map of the vowels. Pull the edge of a consonant to make it long.
* **The mouth**: beside the notes, a head cut in two shows how each sound is made, with **Puffed**, **Long**, **Nose** and **Stress** for the one that is chosen. It follows the singer while the song plays; switch **Follow** off to stay on one syllable. **Mouth, words** hides it.
* **The line**: with **Line**, the voice goes where the hand goes; with **Vibrato**, it swings, wider as the hand goes up. A double click makes the note straight again. The **air** and the **breath** are written as in the flute roll.

Words stay with their notes when these are moved, copied or cut in two, and when the track takes another roll or another instrument.

**The whole song at once.** Beside the mouth, **Words** opens the text as a page: a line for each bar, the syllable that is sung lit as it goes by. **Write**, or a double-click on a line, opens it all to be typed or pasted, even before any note exists; Ctrl + Enter keeps it, Escape leaves it as it was. Only what was changed is read again: the other words keep the sounds that were chosen by hand. A line with more syllables than notes says how many wait.

**Keys that sing the words.** Press **Keys sing the words**, over the notes of the roll, or **Words** beside the drawing of a singer: each key sings the next syllable at its own height, so that a song can be improvised on any keyboard while its words stay in order. The page underlines the one that comes next, and a click on a syllable chooses where to go on from. A chord is one syllable, said by every note. Keys that overlap hold the vowel, and a rest begins the next line; both can be turned off, there or in **Focus → Keys**. Record a take in the Voice roll, and each note keeps the syllable it sang.

**No words yet? Throw the dice.** Under the page, **Tongue** draws a language that nobody speaks, and a verse in it: a syllable on each note, or on each half beat when no note is written. Its sounds are as common or as rare as they are among the languages of the world, its syllables open and shut as theirs do, its words come back, and they are struck where the music leans. **More lines** writes four more under them, as many times as wanted, even past the bars of the roll: the keys sing them, and they take their notes when the roll grows. With every line locked, **Verse** and **Tongue** do the same. **Verse** says something else in the same tongue, and **AABB**, **ABAB** or **AABA** choose which lines rhyme. Each line has its own dice, and a lock that leaves it alone: the others still answer it, even when it was written by hand. With **New each turn**, every syllable is replaced once it has been sung, so that the loop never says the same verse twice; a line that is typed meanwhile is locked at once. Everything can be undone, and the project keeps the tongue as well as the words.

### Splitting the keyboard

The settings button at the top of each module sets its **First Key**, its **Last Key** and its **Octave**. Give the left hand to a tabla and the right hand to a sitar, or stack two modules an octave apart. The sequencer keeps its own notes.

The same settings choose when a module answers. **On release**, it plays as its key comes back up: the speed of the lift sets the stroke and the pedal holds it. **Note Delay** answers up to 200 ms later, by a fixed time or the later the softer. Short notes keep their length, and the late module still rings with the others.

**Weight** says how heavy the keys of a module feel. To the right, it takes a harder stroke for the same note, which makes it easier to play softly; to the left, a light finger is enough. A roll records the note as it was heard, and what is written keeps its strength.

**Hesitation** says how unsure a soft touch is. Played firmly, a note is exactly what the artist meant. Played softly, no two are quite alike, and a held one trembles a little, as the breath or the arm looks for its strength: a voice, a flute and a bowed string alike. A reed and the lips of a didgeridoo steady themselves and move less. Pushing with the modulation wheel or a breath controller makes the breath sure again. Only the strength hesitates: the note never comes late and is never lost. Written in a roll or a pattern, a stroke hesitates the same way each time it is played. The factory sounds have it at 40 %, except the bagpipes, whose bag holds the pressure, and the Voice Organ, which is a machine; at 0, the hand is perfect.

### Tuning the scale

The **Tune** strip on the right moves each of the twelve notes by up to five commas either way (a comma is a 53rd of an octave, 22.6 cents). Keys, held notes, the sequencer and the sympathetic strings follow. Each module has its own scale: choose one by its name (a maqam, slendro, a historical temperament), or turn the notes by hand and save it.

* **All**, under the letters of the modules, tunes the four of them at once. A scale, a tonic or a note that is changed there goes to every module, in one step that undo takes back. Opening it changes nothing: where the modules differ, a note shows three dots and the scale says **Mixed**. A letter goes back to one module.
* **The colours of a scale.** A key or a note that its scale raises turns warm from above; one that it lowers turns cold from below, the more the further it goes, full at a quarter tone. They show on the keyboard, on the keys and the notes of the rolls, and on the names of the steps. The mouse on a key reads how many cents.

### Small bells

On a **Bell**, the settings button replaces the single bell with a set of small ones, shaken together: **Sleigh bells**, **Ghungroo** (a dancer's ankle bells), **Tambourine jingles** and **Frame drum rings**. No two bells of a set are quite alike, and each grain of the **Shake** exciter rings one of them. Frequencies come from Cook and Scavone's [Synthesis ToolKit](https://github.com/thestk/stk). **Grains** sets how busy the shake is, **Size** how high the bells are.

### Exciters

One exciter per module, used by MIDI notes and by its sequencer track:

* **Strike**: Hertzian contact pulse; the contact time follows the mallet hardness (0.3 to 6 ms) and the velocity.
* **Pluck**: the finger or plectrum pushes the body, then lets go.
* **Bow**: rosin friction (Smith & Woodhouse 2000) solved implicitly against the body: true stick-slip at the body's pitch, sustained while the note is held.
* **Blow**: an air jet delayed and saturated on the edge (McIntyre, Schumacher & Woodhouse 1983); hardness overblows to the octave.
* **Reed** is a valve that the pressure shuts. Choose an [instrument](#reeds) for a reed of cane with its own weight, or **Plain reed** for the original model.
* **Lips**: a person sealed on the instrument, from the lungs to the lips. Two lips of flesh buzz between the air of the mouth and that of the bore, and the player tightens them by ear. Try a low held note on **Closed Tube**, or on **Cone** for a flared didgeridoo. **Breath** and **Tension** set how it is blown. The **Mouth** page shapes the air behind the lips: **Jaw**, **Tongue**, **Height**, **Lips** and **Larynx** move the same mouth as the singers', and the drone changes colour because that air leans on the lips. **Call** sings over the drone, **Pitch** sets how far above it, up to a dingo's howl four octaves higher. **Toot** jumps to the next resonance, blown hard through tight lips as on a trumpet. **P** shuts the lips while the belly pushes and the cheeks swell; they burst into the bore when it is let go, so a square LFO, a step curve or a phrase turns it into rhythm. **Nose** breathes in while the cheeks hold the sound. Lips do not buzz into a straw: a bore narrower than a trumpet's is widened to it. On a membrane, the button at the top moves on to the snares.
* **Voice**: a singer from the lungs to the lips. The breath pushes two vocal folds apart, their tension and the draught of air bring them back, and the pulse, its closing and its breath noise come from that struggle: no pulse is played back. The folds have the masses and muscles of Titze & Story (2002), the airway the shapes Story measured (2008), and each leans on the other; on a high note the mouth opens, as a soprano's does. The Voice button of the module chooses a small **Choir**, a **Solo** singer or an **Overtone** drone, and a man, a woman or a child. No choir begins quite together: whoever has the most air sings with the key, the others come in a moment later. A choir or solo singer slides to the note from below, drifts around it and takes a vibrato once it is settled. **Air** is what leaks behind the closed folds, **Pressed** how close they rest. **Throat** adds the folds above the vocal folds: **Squeezed** narrows the way out, as in Mongolian singing; in **Kargyraa** they are slack and close, and beat once for two pulses, an octave below the key ([Sakakibara et al.](https://acoustics.org/pressroom/httpdocs/144th/Sakakibara.htm)). On a **Vocal Tract**, the **Mouth** row moves the **Jaw**, the **Tongue** and its **Height**, the **Lips**, the **Larynx** and the **Velum**, which opens the nose, and **Harmonic** moves the tongue until the mouth rings on a harmonic of the held note (an A at 110 Hz with a 0.17 m tract works well); it can be modulated by an LFO. **Vowel** puts the whole mouth on one of ten vowels, those of *tu*, *peu* and *cœur* included: it turns the knobs of the mouth, and each still moves afterwards. **Ring** narrows the tube just above the folds, up to six times, as singers do to be heard over an orchestra: with nearly the same air the voice gains strength, most of all between 2 and 4 kHz. **Fold Size** gives the singer smaller or larger vocal folds, for a thinner or a fuller voice on the same note. **Fade** is how long the voice takes to die away once the key is up. **Belly** pushes harder for an instant as a note begins, the more so the harder the key is struck. With its **Modulation wheel** on **Breath**, the wheel then has the voice in hand, from a calm note to the strongest one; a breath controller or a **Blowing** curve does the same on any singer, and without breath the folds stop. **Singing words** gives the singer a whole mouth, able to shut: the air is worked out slice after slice, from the folds to the lips and the nostrils, with the teeth in its way and the two small pockets everyone has beside the larynx, which dull the voice a little around 4 to 5 kHz, always at the same place, whatever the vowel ([Dang & Honda](https://results.atr.jp/35th/techreport/TR-H-0189/TR-H-0189.pdf)), so a consonant is a closure that bursts or a narrowing that hisses, made by the jaw, the tongue and the lips on their way from one vowel to the next. Lips that round come forward by about 3 mm, as they do on people ([Hoole](https://issp2020.yale.edu/S08/hoole_08_03_033_poster.pdf)). In an r that rolls, the tip of the tongue, the uvula or the lips are a weight on a spring that the breath throws open again and again, 22 to 30 times a second and never twice the same ([trills of real speakers](https://arxiv.org/pdf/2609.17424)). The folds are then made of slices that meet from front to back, held by nerves that are never quite steady; they are brought together as a voice begins, then let go a little, so that a soft note speaks again after every consonant. It knows 101 sounds that a human mouth makes, by what the organs do and not by language, and the [piano can play them](#speaking-with-the-piano). With no word written it sings the vowel of the **Mouth** row. Four of these singers at most sing at once: each asks for about 18 % of one processor core. Choose **Legacy (0.6.0)** for the earlier choir.
* **Shake**: stochastic grain collisions, PhISEM (Cook 1997): the grains keep hitting at their own rate while the shake fades, only softer (as in Cook's simulated maraca), from 4 seeds to a cabasa's 512 beads; each grain is a smooth Hertzian contact of a tenth of a millisecond (no white-noise steps).

**Knobs that say what they do**: a module's knobs are named after what they set on its exciter and body (a bow's Pressure and Bow Speed, a reed's Breath and Embouchure, a voice's Pressed phonation, a shaker's Shake and Grains; Pluck, Bow, Drive or Hit Point; a string's Diameter, a tube's Bore Radius...). A knob is greyed only where turning it is not heard: every one is measured on every body and exciter by the test suite (less than 1 dB of change, about the smallest a listener hears). On a singer who sings words, a greyed knob says why when it is pointed at.

Every exciter also drives the body's modes above its bank of resonators, through the body's mean admittance (modal truncation residual, Cremer & Heckl): the click of a hard beater on a kick, the edge of a pluck. Self-sustained exciters adapt to the body they play (level and loop gain from the body's mass, damping and drive point), and all exciters are sample-rate independent.

### Sympathy

Six sympathy knobs couple every pair of modules. Bridge springs act both ways between the bodies; their stiffness follows the impedance transmission `4 Za Zb / (Za + Zb)^2` that the GRM network solves, so energy flows naturally where the modes of two bodies meet.

### The GRM network

On the solver thread, cppgrm builds one relational network for the instrument: each body's fundamental and impedance are relations written by the body itself, the material properties are measurements with their uncertainty, and the coupling transmissions tie the bodies together. For keytracked bodies, one more network per semitone reconciles the note (exact), the knobs and the instrument family's measured scaling (within its published spread) into the body that plays it. The solved model reaches the audio thread through a lock-free triple buffer.

For Lips, nothing is played back: the lungs push air through a throat left ajar into a mouth sealed at the lips, whose resonances cppgrm solves from the same measured shapes as the singers' (Story 2008) each time an organ moves. The lips are masses and springs that meet and part; the pressure of the mouth on one side and of the bore on the other push on them, and the flow they let through drives both. The highs of a didgeridoo come from there: from lips that shut sharply, from the bands the mouth lets out, and from what the open end of the bore radiates.

### Room and output

* **[Ableton Link](https://ableton.github.io/link/) (Standalone only)** shares tempo and beat phase with Link apps on the same computer or local network. Turn it on in **Home → Sync** or click **Link** beside the transport. Both switches follow the same session. **Link 0** means discovery is on and no other participant is connected. The number changes as peers join or leave. Link starts off each time Monolith opens.
* **Play** starts immediately when alone. With peers, Play flashes until the next bar of the current time signature. Press it again to cancel. Enable **Start Stop Sync** in Home → Sync on each participating app to share subsequent Play and Stop commands. Otherwise each app starts and stops independently.
* Change **BPM** from either app, even while stopped. With peers connected, the shared tempo takes precedence over scene tempos. Opening a project leaves the shared tempo alone. Tempos above 300 BPM are halved as needed to stay in range. Switching Link off keeps the playback position and restores the current scene's tempo. In plug-in formats the DAW controls synchronization.
* **Home → Sync** in the Standalone sends MIDI clock while Monolith plays. Under **MIDI outputs**, select one or more physical or virtual ports. Set each receiver to external MIDI clock. **Send transport** adds Start, Continue and Stop. A receiver joining during playback gets a song position and Continue at the next sixteenth. The selection stays on this computer and reconnects when the same output returns. **Rescan** retries a busy port. In a DAW, the host handles synchronization.
* Each module chooses what plays it, on its **Keys** page or in **Home**, **MIDI**: one MIDI channel or every one, and in the Standalone one controller, several, or every one. A keyboard can play the sitar while the pads of channel 1 play Beta and those of channel 2 play Gamma; the wheels, the pressure and the pedal of a controller only touch its own modules. **Last key** in Home reads the channel of a pad when it is hit. In a DAW, give each track its own channel.
* Over the **Keyboard**, choose **Distance** and switch **Keys move them** on to spread Alpha, Beta, Gamma and Delta over the full MIDI range (0–127): each module sounds closest near the middle of its zone. Draw its curve with the mouse, or take a ready-made one (zone, narrow or wide zone, low or high keys near, always near), with its own phase and repeats. The graph shows the distances of active notes; pull the edge of the keyboard up for taller curves. The menu beside **Distance** gives the four curves at once (two hands, round the notes of an octave, near in the middle...) and keeps yours: **Save this layout...** makes it available in every project. In the **Room** view, **Depth** controls how far the modules recede and **Phase** shifts all four curves together, wrapping at the ends of the keyboard. Switch **Keys move them** off to return to the places the room gives them.

* **Room**: a physical room. Choose the material of the walls, floor and ceiling (19 measured materials, Vorländer 2008) and how much of the floor is furnished; the room's size sets its volume. Its reverberation time per frequency band follows Sabine plus the absorption of the air (ISO 9613-1), rendered by a 16-line feedback delay network with Jot's per-band losses (accurate graphic equalizer, Välimäki & Rämö). Each module has its own **Distance** from the listener: direct sound delayed and attenuated by the air, and first- and second-order early reflections from image sources (Allen & Berkley 1979). The **Room** button of its panel switches it off: every module then leaves dry, at the level of its direct sound.
* **Master stage**: gentle compressor, asymmetric tube-like saturation (warm second harmonic) and a soft ceiling: the output approaches 0.98 and **never clips**. A note at the default force peaks well below the compressor (about -20 to -7 dBFS depending on the body), so only very hard hits and dense chords lean into the warm saturation.
* **No jumps**: changing a body while it rings (material, size, an LFO...) keeps the output continuous; the new body's own level comes with the next note.
* **Audio In 1 to 4** follow the other channels on the left of the mixer. Master sits alone on the right. Select an input strip, choose a mono source or stereo pair and adjust Gain, Pan, Distance and Compression. Compression blends in the same gain reduction as the instrument voices. They all start off. None adds a sequencer track.
  * Click the input name in the detail panel to rename the strip throughout the project, including the Room and Sympathy. A blank name restores the original label. DAW bus names stay fixed so the host can identify the physical routing.
  * On Windows, **Home → Audio → Audio system → ASIO** lists installed drivers under **Device**. Select the interface's native ASIO driver or an installed alternative such as ASIO4ALL. One driver handles both directions. **Inputs** enables the lines and **Driver control panel** opens the driver's own settings when available.
  * In the Standalone, choose the input device in **Home → Audio**. Up to 16 channels are available. Select a source in each strip and turn on **Monitor inputs** for all the strips. New and older projects without a saved route start with monitoring off. The project restores monitoring only when the driver, devices and active channels match. **No inputs** indicates an unavailable route. After a change, check both sources and choose **Confirm inputs** to authorise the new route. Save the project to keep that choice. Use headphones with a microphone to avoid feedback.
  * In a DAW that routes audio to instruments, enable the plug-in's Audio In buses, send tracks to them and select the corresponding bus and channels in the mixer. An unavailable channel stays silent.
  * Drag **1** to **4** in the Room to move the inputs independently of key distance. In **Sympathy**, choose an input and pull a connection to excite a module. Muting the strip hides its direct sound while the module keeps responding. New Empty projects start with every connection at zero.
  * In the compact Sympathy panel the centre shows **In 1** or **In 2**. The selector keeps the full name. If a body's response grows rapidly or stays too loud, the affected input send fades out. It fades back after the input and response have both been quiet for half a second. The direct monitor remains independent, so a microphone can still feed back through speakers.
* **Multiple outputs**: besides the main mix, each module has its own stereo output (Alpha, Beta, Gamma, Delta), dry and panned, to process every body on its own channel in the DAW. The **Dry** / **Room** button of its mixer strip lets that output carry the room; the four module outputs exclude external audio inputs. Enable them in the host (in Bitwig, the device's chain outputs).
* **Pans** start centred.
* **Damper**: released notes are damped as much as the Damper knob says, from ringing freely to a piano damper. At low damper settings, strings ring naturally and can be held by the sustain pedal.
* **Module switch**: the switch at the top of a module turns it on or off. Off, it keeps its body and its knobs. Picking a body switches it on.
* **Folded modules**: in **Overview**, ON/OFF leaves the layout unchanged. **Empty** starts with all four modules open and only the first switched on. Click the column to open it, or fold any module with the small arrows under its settings: it goes on sounding, and its column shows its level. The session remembers which ones are folded.
* **Module inputs**. Three small buttons under the drawing of each module, in **Overview**, say what plays it: the keyboard, its track of the sequencer, or both. With both off it only answers the other modules, by sympathy. Turning one off releases the notes it holds. The third button sets whether the body follows the notes or keeps its own pitch. The same switches are in **Focus**, under **Keys**.
* **Notes at once, breath and keys**. On the drawing of each module, under its power switch, small buttons choose how many notes it plays: one, one in legato, or chords; a string instrument can also play one note on each string, in legato or not. Where somebody blows or sings, a second column chooses their [breath](#breath). Another says what the keys are, where the instrument leaves the choice: on a struck head, **notes** or **pads**; on a flute, **finger holes**, **one pipe a note** or **one pipe, no holes**. The **Drum** and **Blow** pages say the same. The first three knobs of a card are always **Gain**, **Pan** and **Distance**.
* In **Keys play scenes** mode, which exists inside a DAW only, MIDI keys launch scenes globally. The sequencer button of each module still decides whether it receives steps. Each scene and preset remembers its module inputs. Sounds saved before these inputs existed keep their keyboard setting, with the sequencer on.

### Modulation

Each module has **eight independent LFOs**. Tabs 1–8 select the LFO to edit. The others keep running. Choose sine, triangle, saw, square, **Chaos** for stepped sample and hold, or **Smooth S&H** for curved transitions between random values.

Use **Body** for module controls, including pan and the Lips gestures. Target labels follow the body and exciter. **None** releases a destination. Each parameter accepts one LFO per module. Occupied targets, self-modulation and connections that would create a feedback loop are unavailable. If an old preset or host automation assigns several LFOs to one target, the lowest numbered valid assignment takes priority.

Use **LFO** to modulate another oscillator in the same module. **R1–R8** control speed in hertz or the rhythmic division when Sync is on. **D1–D8** control depth. To try a moving mouth on a held note, select Lips, then follow these steps.

1. On LFO 2, select **Body → Tongue** and raise Depth halfway.
2. On LFO 3, select **LFO → D2**. Raise Depth to vary how far the tongue moves.
3. On LFO 4, choose **Smooth S&H**, select **LFO → R3** and raise Depth. LFO 3 now speeds up and slows down as it changes LFO 2's depth.

Free rates range from 0.05 to 20 Hz. The small metronome beside the pace, in **Gestures** and on each card of **Overview**, makes it follow the tempo; **T** then counts in triplets. In **Focus** both are written out. Sync follows the host tempo from eight bars down to a thirty-second note. What turns around a module, in **Gestures** and in the **Mixer**, is as plain as its depth, and gone without any. However many turn at once, each keeps an orbit of its own. Modulation rings preview the movement. Individual voices can run at different phases.

### Sequencer

* Four tracks, each open or folded on a line that shows its whole sequence, with its play, solo and mute buttons and the circle of its loop. The arrow and the name at the left of a track open it or fold it; the two buttons at the left of the scenes open or fold them all. When a single track is open, it follows the module you choose elsewhere; with several, or none, nothing moves. Tracks that have no room scroll.
* **On a line**, click a cell to write a step: it strikes where the module strikes. Double-click a step to remove it. Its note, its force and its place are set on the open track. The line shows them: each step says what its circle says on the open track: the longer it is, the louder; its height is where it strikes, its colour how hard.
* Each track has its own number of bars, up to eight. Each step has its own pitch and velocity. A normal note lasts one step. Three narrow per-step lanes control velocity, the exciter's drive point and its hardness independently. The last two labels follow the selected exciter, with full parameter names on hover; right-click to restore the module setting or velocity-shaped response.
* **Bars of a track**: the circle at the right of a track turns with it and shows the bar you see. The buttons under it add a bar or take one away; the other tracks keep theirs, so a one-bar tabla can turn under a four-bar melody. Click a part of the circle to see that bar, right-click to repeat what is written or choose a length. **Lanes follow**, in the header, keeps the bar that plays in sight.
* **Place a note** by clicking a step: it is struck where you click, from one end of the body to the other. Drag it up or down to move the strike, sideways for its velocity; the wheel sets its hardness. Double-click removes it.
* **Every track, or one alone.** The button that shows one thick line between two thin ones, in the header of the sequencer, goes from one to the other. Alone, a track has the whole panel: its roll, or its steps with their velocity, strike zone, hardness and three knobs of your choice under them; **A B G D** go from track to track. Until it has a roll, the cards of those its instrument can take stand there, each with what it is for; they are the same where every track is shown, and lie down where there is less height. A track whose module is off, and where nothing is written, says so and has the switch that wakes it. Overview and Focus leave the sequencer as it is: in Focus, the module that is shaped and the track that is written are two choices.
* **Names**: each track shows the instrument of its module. Double-click the name, on the track or anywhere else it is shown, to call it what you want. The name is saved with the sound (preset, scene, project). Another instrument on the same module has its own name; leave the name empty to get the original one back.
* **64 scenes** (banks A to D, 16 each), chosen in the sequencer's header. A scene holds a tempo, a meter, a sound, and the patterns of every track. Right-click a scene to copy, paste, clone it to the next free one, or clear it. A lit dot marks a scene in use.
* **8 patterns for each track**, in every scene: the row of keys beside its buttons, and in the bar of its roll. Each has its own steps or notes, its own bars and its own curves. Click one to see it: the track plays it from the next bar, from its first step, while the other tracks go on. Until then the one you hear stays lit and the new one blinks. With **Live** on, the track goes on showing the one you hear, and the new one appears when it starts: a second click on it, or a click on the one that plays, takes it back. Going back to a scene brings back the patterns you chose there. Right-click a key to copy, paste (on any track, in any scene), clone or clear a pattern. On the open track, the same tools stand under the keys, with the arrows that move the whole pattern by a semitone or an octave. A tanpura that plays by itself has no patterns: its keys are hidden.
* **An instrument for each pattern**: a track may change instrument from one of its patterns to the next, a sitar in the first, a flute in the second. Go to a pattern and choose: the menus of the module, its sounds or its dice are for the pattern you see, and the others keep what they had. It comes in at the bar, with its first note. A blank pattern has the instrument of the one you come from. A knob turned is turned for every pattern that plays the same instrument. The fader, the pan, the place in the room, the keys and the scale stay those of the module. Hold the mouse over a key to read who plays its pattern. Copied or cloned on its track, a pattern takes its instrument along; on another track, it brings its notes alone. Right-click a key to give its instrument to every pattern. A template dresses the whole scene, all its patterns; undo brings back the ones you had.
* **The dice** draw a pattern at random, on the steps or in a roll, where the curves stay. Under them, the root, then the scale and its mode: the modes of the major and the two minor scales, the pentatonic ones, a few others, and the ragas. The whole sequencer has one key, so that the tracks go together. The notes follow measured rules of melody: small steps round a centre, a question, an answer, and the root at the end. Rhythms are drawn on the strong places of the bar, or spread evenly like a tresillo or a samba. A drum goes from its deepest strokes to its lightest.
* **What the dice draw** is chosen with the small sliders beside the key: a rhythm and its notes, the rhythm alone or the notes alone. The dice can listen to another track, and play in its silences or on its strokes, with notes that agree with those that ring there. A track can also follow the one it listens to: when that one is drawn, it is drawn again after it, as long as the two patterns play together (the same number, in the same scene). One undo brings everything back. The dice never ask, even over notes written by hand: undo gives them back.
* **How intense the dice are**: a track that follows **Feel** is drawn as intense as Feel has it at that moment. Low, the next throw has few notes, soft, held, close to home. High, it has many, stronger, shorter, higher and further apart; a drum goes from its deep strokes to fills. What plays now does not move. Without Feel, the dice are the usual ones.
* **Feel**: a track that follows what is played on the other modules and the inputs, never what is played on itself. The harder and busier the phrase, the firmer its strokes; when the musician stops, the momentum goes on for a while, then settles. Switch it on with the flower of a track, on the card of a module, or in the **Feel** view.
  * **Min**, **Middle** and **Max**, in the Feel view, hold each module where the artist wants it: how light its strokes may become, where they stand when the musician plays as usual, how firm they may become. All at 50 %, the part is played as it is written.
  * The **Feel** view shows everything at once, as a flower: a petal for each module and for each audio input. The outline of a petal is how it answers, so its knobs shape it: **Level**, **Threshold**, **Curve** and **Tone** for an input, **Min**, **Middle** and **Max** for a module. **Influence** says how much whoever leads moves the others, **Sensitivity** how much whoever follows lets itself be moved. It fills up to where the strokes stand now. The gold line round the flower is the bar, the first beat at the top: each stroke is written there, as broad as it is firm, in the colour of who plays.
  * **Loose**, **Mirror** and **Answers** belong to a percussion that follows. **Loose**: how freely its hands land beside the grid, the way of the artist who leads. **Mirror**: how much of that rhythm comes into its own; a figure that comes back is taken up, twice as fast or half as fast, and the written strokes stay in place. **Answers**: when the phrase stops dead, how willingly it takes up that rhythm alone, then leaves the floor.
  * The matter of a petal is cut by the way the body of that instrument vibrates: another body, another figure. The same **ornament** stands on each track, in the circle of its bars, and wakes from its middle outwards as the energy rises.
* **Tracks leave each other room**: whatever is thrown hears all the others. It plays less when they play a lot, in their silences between the beats, and out of their register. Thrown together, the most intense goes first.
* **MIDI mode**, inside a DAW (automatable, never changed by a preset): **Notes** or **Scenes**, at the top, with what the keys do written beside. The keys play the instruments, or they launch scenes from C1. In the application the keys always play notes, and a pad launches the scene whose button it has [learned](#midi-and-sessions). With **Live** off, hold a key to launch its scene on the next step. Release and press it again to restart from step 1. A repeated note-on while the key is held keeps the scene running. Optional **Live** mode queues the next scene, or the next pattern of a track, for the next measure and can be cancelled by clicking the pending one again; while stopped, changes are immediate.
* **Shared preset state**: scenes can reference different presets, and the knobs turned in one are turned at once in the others that use the same preset, on the same instruments, before saving. An instrument chosen in a scene is for that scene alone, and so is the **Key Distance** of the room: its switch, its depth, its phase and the curves of the modules. Saving from any linked scene updates the preset for all of them. Selecting a scene updates the panels and preset list without changing the sound of the scene currently playing in the DAW. In scenes mode, a scene's sound is switched at its launch point and solved in advance for a seamless change.
* **Meter and tempo** belong to each scene. A new scene inherits the previous settings. Auto follows the DAW signature and bar position, with 4/4 as the default. Choose a signature to override it. The available meters span 1–6 over 2, 1–12 over 4 and 1–16 over 8 or 16. Unsupported host meters fall back to 4/4. The DAW always controls tempo. Standalone recalls each scene's BPM.
* **T** divides each denominator unit into three. In 6/8 the two shaded groups contain six sixteenths each, or nine triplet steps each. The circle of the track shows the parts of a bar longer than its steps. Changing the grid preserves hidden steps. In 5/8 the shading groups eighths as 2+3, in 7/8 as 2+2+3.
* **Track Play/Stop** queues a change at the next bar. Gold means pending. Click again to cancel. With transport stopped it sets the track's initial state. Mute and Solo remain separate.
* **Hold** a drone by Shift-clicking a step number. An H sustains through rests and across the loop until another attack or stop. Shift-click again for a normal note.
* **LFO Sync** has a separate T per oscillator. Three cycles occupy the time of two. Bar divisions follow the meter. Note divisions follow the quarter-note clock.
* **Auto tanpura**: give a module the four strings of a tanpura and its track gets a button to play by itself. The steps give way to its four strings, each as thick as it sounds. It plays at its own pace, with the transport, or alone when you press the play button of its track. [Timing and sources](docs/ROUTE.md).
* The playhead follows the sounding pattern while it is visible. In a DAW, the **Host Playing** indicator reflects the host transport even when no sequencer note is sounding, and stays steady across clip-loop boundaries.
* **Velocity, strike zone and hardness**: each step can override the module's strike position and the velocity-shaped hardness, in addition to its velocity. Keyboard velocity also shapes each note's exciter response without changing notes already ringing.
* **Step curves**: click a step's note to open its window. Below the notes, four curves run over the steps of the track: the velocity, and three on a knob you pick from a menu (force, tongue, size, pan, damper…). The knob sets the top of the curve and each bar plays a share of it. A knob with a centre, like Tune or Pan, is brought back towards that centre. Drag to draw, right-click to give a step the knob's own setting.
* **Tune** knobs mark octaves and have a firm detent at each octave. In the snare section, all four controls, including **Level**, fit on one row.
* **Slide**, as on a TB-303 but with no oscillator: light the **S** under a step to tie it to the next one. The note is not released and not struck again; the body glides to the next note (22 ms time constant, the 303's), changing its geometry on the way.
* **Transpose** a whole track with - and + (shift: an octave). Notes are picked on a compact grid, one row per octave, that keeps the plugin window's scale in any host.
* **A roll from the start**: a track nobody has written in shows the cards of the rolls it can take, **Steps** among them, in the place of its steps. A click chooses one. Folded on its line, it keeps its steps, and a click there writes one. Another can be chosen at any time, and what is chosen stays from pattern to pattern and from scene to scene. A template, or the sound of a module, brings its own roll and is saved with it: strokes on steps, a didgeridoo on a line, a flute on keys. The notes already written stay as they are, and a roll that could not say them is left out.
* **What plays a track**: click its piano. The first time, the cards ask how it is written; from then on the click opens its roll, and the menu at its left shows the cards again. Nothing written is lost by going from one to another. A blank pattern opens in the roll its track was in, from pattern to pattern and from scene to scene, until you choose another one there:
  * **Steps**: one stroke a step, in the lane. **Curves over them** opens the roll above the steps, for the curves of the knobs, and the steps go on playing.
  * **Piano roll**: notes held as long as wanted, on their keys.
  * **Drone roll**: one breath, one line. Draw its pitch over the keys (it falls on a key when it passes near, Ctrl sets it free), right-click to put a toot, a call, a P or a silence. For a didgeridoo, a singer, a bow, or anything that holds.
  * **Flute roll**: the fingers, and below them the **blowing** and the **lips**. A line shows where a real pipe climbs: push the breath over it and the same fingering sounds an octave up, then falls back lower than it left. Play along while recording, with the modulation wheel or a breath controller, and the breath writes itself. For a flute; a reed, or the lips on a didgeridoo, can have the same curves in their own roll. Over the notes, the **air** left in the lungs: a click writes a **breath**, as the comma of a wind part, and the note stops there. A red one marks where the player would run out, and **Find the breaths** writes those that are missing, at the end of long notes. **One octave** puts the notes where the fingers are, a dot over a note for each octave the breath adds; switched off, every note stands where it sounds. **Climb** makes a note leap where the hand drags, **Vibrato** makes the breath swing there. A flute without holes has its harmonics for lines.
  * **Voice roll**: a syllable on each note. For a singer; words are heard with the **Singing words** style. See [Writing a song](#writing-a-song).
  * **Strings roll**: the four strings of a tanpura. Pull a stroke along its string for its moment, up or down for its force, and the gold line for the pace of the whole.
  * **Paint roll**: draw the music by hand, in the scale and the rhythm of the track. **Legato** joins the notes in one stroke, **Staccato** dabs one attack a cell. The other pencils touch what is there: **Force**, **Hardness**, crescendo and decrescendo, accents, ghost notes. **Animate** makes a stroke, or the stretch between its two pins, wave like a snake, woken by the strokes of its own instrument, and by those of the others when it follows them with **Feel**; the pitch waves with it. Drag a pin to move it.
* **Phrases**: a phrase is written in a roll, in place of the four grids. A phrase holds notes of any length and one curve for each knob of the module (breath, lip tension, tongue, jaw, call, P, strike point, pan…), with no limit in bars. Overlapping notes ring together, as they would under a hand: the module's **Notes at once** (Focus, Keys) says which of them share a string. The button beside the lock makes one line of them instead, and they slide. Notes with a gap are attacked again. A note that fills the loop goes on without a new breath, and a string is struck again at each turn, unless its key was held down there while it was recorded.
  * Choose what to draw in the menu next to the track's name; the notes and the other curves stay visible behind. Double-click adds a point or a note, a second double-click removes it. Drag to move, Alt-drag a line to bend it (or a note for its velocity), hold Ctrl to ignore the grid. The pencil draws freely.
  * **The next note is as long as the last one.** Pull a note to its length, and the ones written after it have the same, until another grid is chosen. None goes over the note that follows: it stops where that one begins.
  * Drag over the board to select. The right click cuts, copies, pastes, duplicates, splits and loops the selection. Two fingers on a touchpad, or the wheel, go up and down the notes; sideways, or with Shift, along time; with Ctrl they zoom on the pointer. A line at the edge marks the notes out of sight. The arrow at the right makes the editor taller.
  * The gold strip is the loop. Its button switches it off and keeps the range.
  * **A note looks as it sounds.** Thick when it is played hard (its velocity and the force together), paler when what strikes it is harder, bent where its pitch goes, and fading as its body dies away: more loss, a shorter fade. A bow or a breath holds its note, so it does not fade. Click a note, or several, and pull the numbers that appear above the roll: velocity, force, hardness, loss, tune. The velocity belongs to the note; a knob is written in its curve, for as long as the note lasts. Draw the curve instead, and the notes change with it.
  * **Shapes** writes a ready-made gesture in the selection, or in the whole phrase: accents, di-ri-di-ri, barks, breaths before the bar, waves and swells.
  * **Record** (the disc) writes what you do while the sequencer plays: the knobs you move, with the mouse or a MIDI controller, and the keys you play: in the track that is chosen, on its steps or in its roll, without opening anything. Arm tracks with the disc beside their solo and mute, and those take the keys together instead, each the ones of its own zone. The button beside Record offers **Overdub** to add notes and **Rewrite** to erase old notes as the playhead reaches them. Rewrite can start at the first note of each bar, the first note of each loop, the first note of the take, or immediately, even in silence. Stopping Record leaves the rest of the pass intact. Grid timing is a separate choice. Right-click Record and choose **Learn as Latch** to toggle recording with a MIDI pad or **Learn as Trigger** to record while the pad is held. A knob replaces its curve from the moment you touch it until it has rested for two beats; the other curves stay. The whole take is undone at once.
  * **Quantize** (the grid beside the snap menu) brings the notes you play to a grid, while you record or afterwards: from quarters to thirty-seconds, straight or in triplets. **Strength** says how far they go, and what is left is your own timing; **Swing** delays the second of each pair; **Ends too** squares the lengths as well. What you played stays in each note, with a mark where your hand was: **As played** gives it back at any time. A note you move with the mouse stays where you put it, and the right click brings chosen notes to the grid or leaves them as played.
  * A curve takes the place of its knob while the sequencer plays; the LFOs and the DAW's automation of the other knobs go on. The keyboard keeps the knobs as they are set.
  * **Close** leaves the phrase in its track, with its piano. Scroll and zoom there with the wheel or the buttons, choose the notes or the curve of a knob, and edit in place. The button with four corners opens the roll again.
  * The keys of the piano go down when they are played; click them to hear a note.
  * **Steps** gives the track back to its steps and keeps the phrase.
* **In a DAW, the host is the master**: the sequencer follows its transport and tempo, sample-accurately, from the very first sample after play, a relocation or a loop jump. The host owns the main Play button and the tempo. Individual tracks can still be queued or stopped.
* **Standalone**: its own clock, play / stop (button or space bar) and tempo. Live scene changes apply immediately while stopped.
* Scenes and patterns are saved with the session. In a project from before the scenes, each of the 64 patterns opens as a scene; one from before those opens in A1.

### Recording and editing a take

In the Standalone, what is heard can be recorded, listened to and edited without leaving the window. In a DAW, the host records.

* **Record**: open the **Mixer**, click **Master**, then the round button. Everything that leaves the master is recorded in stereo, without the metronome. The take is written while it is played: a power cut takes its last second and no more. While it runs, a red mark and its time stay in sight under **Master**, or on the mixer button when the mixer is closed.
* **Format and folder**: WAV 24-bit, WAV 32-bit float or FLAC 24-bit, in the panel. Takes go to `Music/GRMi Monolith/Recordings`, one folder a project; choose another one in the panel or in **Home → Folders**.
* **The takes** are listed beside the button, the newest first; the button at the right sorts them otherwise. Listen, rename (double-click or F2), edit, delete: a take that is deleted goes to the trash of the computer. The small scissors mark one that was edited, and the list plays it that way.
* **Film the window**: the camera beside the round button films this window with what leaves the master, in an MP4 beside the takes (H.264 and AAC, 30 pictures a second, up to 2560 x 1440). A second click ends the film, and the panel opens its folder. Sound and pictures keep together, a take can be recorded meanwhile, and the film goes on when the window is covered, resized or shows another view. What is filmed is safe as it is made. The file keeps the size the window had at the start, so choose it first; menus and dialogs that open over the window are not filmed. Windows 10 or later, in the Standalone; not yet on macOS and Linux.
* **Edit a take**: click it. It opens in place of the view, and Escape closes it. The recording itself never changes: what is made of it is kept beside it, in `Edits`, and comes back when it is opened again.
  * Drag to choose a stretch, then **Cut out**, **Keep only** or **Silence**; copy and paste as anywhere else. A double-click on what was cut out brings it back. Pull the two handles at the top, or turn the knobs, to fade in and out.
  * Ctrl and the wheel zoom around the pointer, the wheel alone goes along. **Time** or **Bars**: the bars are those the take was played on, and a selection holds to them. **Follow** can be switched off.
  * **Compress** brings what is strong and what is soft closer, and the take stays as loud as it was. **Loudness** brings the whole of it to -14 LUFS for streaming, -16, or -23 for broadcast; its true peak never goes over -1 dB. What it was and what it becomes are written under it, and it is all heard before anything is exported.
  * The wave is drawn as it is heard: fades, **Compress** and **Loudness** change its shape in gold, over the shade of what was played.
  * **Export** makes a file of what is heard: WAV, FLAC, AIFF, MP3 or Ogg Vorbis, with its depth or its rate. The music goes on meanwhile, a click stops it, and a file only takes its name once it is whole.
  * Space plays, L loops the selection, **Original** lets the untouched take be heard. **Alone** silences what is played while a take is heard; off, the two add up.
  * Ctrl+Z, Y, X, C, V, A and 0 (see the selection), Delete, Home, End and the arrows work there, and never touch the project.
  * Closed or saved with a take in the editor, the session comes back with it, and with **Master** chosen in the mixer.

### Sounds, templates and projects

Three things can be saved, from the smallest to the largest:

- a **sound** is one module. The shelf icon of a module opens the sounds it can take, whichever module they come from. The module keeps its place, its keys, its scale and its tracks.
- a **template** is the four modules with their sympathy and their room. The name at the top right opens the templates. The sequences stay as they are.
- a **project** is everything: sounds, sequences, mixer and look. The standalone keeps it in a file of its own (Ctrl+S); a DAW keeps it with its session.

A template is only a place to start from: choosing one changes the sound, one undo gives back the former one, and what you change afterwards belongs to your project. Nothing is ever written back into a template by itself.

Sounds and templates open in the same browser: by category, or by typing a few letters of a name or a category. A click takes one and the browser stays open to compare; the up and down arrows go from one to the next, Return or a double-click closes it. **Save as a template…** (or **Save this sound…** for one module) keeps what is heard. Right-click one of yours to rename it, move it to a category (make as many as you like) or delete it.

Another sound or another preset leaves the **Gain**, **Pan** and **Distance** that were turned where they are, and a double-click brings each of them back to what it came with. A singer with words takes up again the keys that were chosen for the last one: notes, a mouth or the words. A preset of your own comes back whole, as it was saved.

**Init** restores the default sound. The factory templates are built in and never change: save one to keep your own version.

| Factory sound | Starting point                                                                                                                                                |
| ------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Piano         | Play the keyboard and vary the attack velocity.                                                                                                               |
| Sitar         | A sitar on its own body, heard as its table sends it. Play the melody on Alpha, overlap two keys to slide, sweep the rhythm strings with C1. Start transport for Gamma's automatic tanpura. |
| Electric Sitar | The former Sitar: a heavy string on a jawari, heard by pickups. |
| Man Singer, Woman Singer, Children Choir | Hold the same note on the first two, choose another Vowel, then turn Ring and Fold Size. |
| Singer with Words | Opens in the Voice roll: write notes, then a syllable on each. See [Writing a song](#writing-a-song). |
| Speaking Voice | Hold C1, then F2: *pa*. Add C#1 for *ba*, D#1 for *ma*. Hold C3 to sing them. See [Speaking with the piano](#speaking-with-the-piano). |
| Mongolian Throat, Kargyraa | Hold a low note and turn Pressed for the grain, Harmonic for the whistle. |
| Voice Organ   | Hold a chord and listen to how the four modules blend.                                                                                                        |
| Didgeridoo    | Hold a low C and push the modulation wheel, or turn Tongue. Raise Call for a howl, switch P on and off for rhythm. Shift-click a sequencer step to sustain the drone. |
| Tabla         | C, C# and G# play the bayan, D to G the dayan, A, A# and B both. Open Drum to read the stroke of every key.                                                    |
| Djembe        | C is the bass, D the tone, E the slap. The black keys are the other hand.                                                                                     |
| Darbouka      | C is the doum, D the tek, E the ka, F the sak.                                                                                                                |
| Daf           | C is the doum, D the tek, G shakes the rings.                                                                                                                 |
| Tambourine    | In each octave, C strikes the centre and B the rim. Hold a key to keep shaking.                                                                                    |
| Sleigh Bells  | Hold any key to shake. Velocity sets how hard.                                                                                                                |
| Ghungroo      | One short note for each step of the dancer.                                                                                                                   |
| Guzheng       | Play the white keys D, E, A, B and F#: each one is an open string. Notes between them press the lower string. Push the pitch wheel up to bend like the left hand. |
| Sarod         | Play from C3 up. Overlap two keys to slide. The skin under the bridge is Beta. Open Body for its Chikari and Tarab strings. |
| Bansuri, Shakuhachi, Ney, Quena, Xiao, Pan Flute, Native American Flute, Concert Flute, Alto Recorder, Dizi | Hold a key and push the modulation wheel until the note leaps, then let it come back. Overlap two keys to tie them; Finger Slide sets how the fingers go. |
| Fujara, Koncovka | Pipes without a hole: only their harmonics are there. Climb slowly from the lowest one, G2 for the Fujara and C4 for the Koncovka, and tie the notes. |
| Clarinet, Bass Clarinet, Crumhorn, Tenor Saxophone, Oboe, Bassoon, Shehnai | Hold a key and push the modulation wheel to blow harder. Overlap two keys to tie them. Play the Bass Clarinet and the Bassoon below C4. |
| Midnight Clarinet | A reed that goes lower than its family. Play it below C3, slowly. |
| Duduk, Shehnai and Sur, Cave Duduk | Play the melody: a second player enters under it with the first note, and leaves after the last. Its key is C1. Play the Cave Duduk below C3. |
| Highland Bagpipe, Uilleann Pipes, Launeddas | The drones start with the melody. C1, D1 and E1 stop each of them, or start them before anything is played. |
| Storm Flute, Giant Bamboo, Ice Flute, Paper Flute | Flutes that nobody has carved. Open the Blow page: all that makes them is there. Play Giant Bamboo and Paper Flute below C4. |
| Sitar and Tabla | The left hand drums below C3, the right hand plays the sitar from C3 up. Start transport and a tanpura joins them. |
| Manjira       | The small cymbals that keep time beside a sitar. Hold the key to let them ring, release to close them.                                                        |

For a descending sitar bend, press MIDI 60, 64 and 67 together, then release 67 and 64 in turn. Use **Keys play notes** for the melody. In a DAW, choose **Keys play scenes** when the keyboard should launch scenes instead.

Each of yours is a `.grmpreset` file under `GRMi Monolith/Presets` in the user application data folder (`Presets/Modules` for the sounds of one module), with its category inside, so that it can be shared as it is. Up to 0.6.4 the plugin was called GRM Monolith: its sounds and settings are copied to the new folder at the first start, and the former one is left as it is. Sessions saved in a DAW find the plugin under its new name. Templates leave the MIDI mode unchanged. The session remembers the selected template and the edited sound.

- **Standalone** puts an asterisk beside the name of the project as soon as something is not in its file. Looking at another page or another scene, playing, Live and the metronome do not count, and neither does what you undo. Ctrl+S saves the project and asks where the first time. Closing the window with something unsaved asks: save, don't save, or cancel. What you refuse does not come back.
- **If the application stops by itself** (a crash, a power cut, the end of the Windows session), nothing is lost but the last seconds: the session is kept each time you save, and every 20 seconds while you change something. The home then offers to resume it, and the asterisk tells that it is not in its file yet.
- **In a DAW**, Ctrl+S stays with the host and there is no asterisk: saving its session preserves everything.

### The first visit

The first time the window opens, a minute behind the curtain: a short visit of the real window, in the dark. One light goes from an instrument to the threads of sympathy, the room, the tracks, the gestures, Focus and Home, with two sentences at each stop. What is lit first can be pulled and heard at once. The visit can be left at any moment (Escape, or **Take a seat**), changes nothing in the project and gives the view back as it was. **Home**, **Behind the curtain** opens it again.

### Songs to begin with

**Home**, **Display** sets the size of the window and hides the tooltips for whoever knows the place by heart; a knob that is grey goes on saying why.

**Home**, **Demos** holds six songs written for the engine, phrases, strokes and breath included. One click puts a song in the window, and everything in it can be opened and changed; taken again, it is as it was. In the Standalone it starts by itself, in a DAW the DAW starts it. What the window held is never replaced without a question.

| Song | What plays | Where it comes from |
| ---- | ---------- | ------------------- |
| Evening raga | A sitar over a tanpura, then a tabla joins | Raga Yaman; the scale and its phrases are the tradition's, this melody was written for the demo |
| Delhi kaida | A tabla alone: theme, variations, tihai | The kaida taught to every student of the Delhi school |
| An dro | Two flutes, a guitar and a frame drum | Two traditional Breton an dro, as noted by the players of [The Session](https://thesession.org/tunes/9164) |
| Drone and sticks | A didgeridoo and clapping sticks | An original piece; it quotes no clan song |
| Steppe | Throat singing, a bowed fiddle and a trotting drum | The technique of khoomei; the melody was written for the demo |
| Prelude in E minor | One piano, both hands on one track | Chopin, opus 28 no. 4 (1839), checked against [an encoded edition](https://github.com/craigsapp/chopin-preludes); its time and its forces are those of a hand |

The songs are written by the scripts of `tools/demos`, note by note.

**Ctrl+Z** undoes an edit. **Ctrl+Y** or **Ctrl+Shift+Z** redoes it. Use Command instead of Ctrl on macOS. History covers knob gestures, scenes, patterns, sequencer edits, preset selection, instrument names and MIDI Learn. It leaves preset files, playback and incoming automation alone. A DAW may intercept shortcuts before they reach the editor.

### MIDI and sessions

* **MIDI Learn** is saved with the session. Right-click a knob, choose MIDI Learn, then move a controller or play a note. Do it again with another one, on the same device or on another: both move the knob, and the last one that moves has it. The same controller can also be learned by as many knobs as wanted. The label under the knob shows the first of its controllers and how many more there are; the menu names each with its channel and its device, and forgets them one by one. Notes set knobs by velocity and return them to minimum on release, without playing a musical note. In a DAW, which does not say which device speaks, the channel tells two controllers apart. An unplugged device keeps its links, and a new project begins with none.
* **Every link at a glance**: **Mapping**, in the bar on the left, opens a panel at the side of the window, which lives on beside it. All that can follow a controller is lit; what does already says which. A click on one, then a move of a control or a hit on a pad, links the two; a second click or Escape gives up. The panel lists the controls one by one, with all that each moves. A control that moves lights its card, or says that it moves nothing yet. Each link of a knob has a **min**, a **max** and **Invert**, so that one controller can open a knob while it closes another. The menu of a control puts another in its place, hears it from another device or from any, or forgets it. In a DAW it all works the same, without the names of the devices.
* **Mappings for every project**: the name at the top of that panel saves the whole mapping, ranges included, takes one back in any project, and can give it to every new one. Each is a file in the folder of the presets. On another computer, controllers are recognised by their name.
* **Lights on the pads** (application only): a pad that presses a button lights up with it, whoever pressed it, and blinks while it waits for its bar. Most controllers light a pad when its own note is sent back: that is what the application does by itself. For the others, **Pad lights** in the same panel holds the message, written in hexadecimal with a few letters for what changes from a pad to the next, and the value each module gives it, often a colour. A message can be saved under a name; the one of the Arturia MiniLab mkII, as its users have read it, is there already. Nothing is sent in the thread of the sound, and the pads are left dark when the application closes.
* **Pads that press buttons**: right-click Play, Rec, the play button of a track, its Rec button, its dice or those of the whole sequencer, a page of scenes (A to D) or a scene, choose **Learn as Latch** or **Learn as Trigger** where available, then hit a pad or move a controller. Once linked, selecting a mode keeps the pad. **Learn another** adds a pad and keeps the mode: a button may have several, and as a trigger it is let go with the last one. Escape cancels learning. From then on that pad presses the button and plays no note. In the same menu, **Latch** turns the button over at each hit and **Trigger** keeps it on for as long as the pad is held. Dice in Latch draw new notes at every loop until the next hit; in Trigger, once a hit. A scene pad picks one of the sixteen scenes of the page that is shown. It all goes on with the window closed.
* The whole state (parameters, sequencer, MIDI mappings) is saved and restored by the host; sessions from 0.1 are read.

---

## Architecture

```text
  MIDI and host transport
            |
            v
  +-- Audio thread (processBlock) --------------------------------------+
  |  StepScheduler: step boundaries on their exact sample              |
  |  block rendered in ranges split at every MIDI event and step        |
  |  Engine: 8-note polyphony (+ fading spares) and a sequencer voice    |
  |    ModularVoice: 4 ResonatorBanks, their ExciterRacks, LFOs,        |
  |                  SympatheticCoupling                                 |
  |  RoomDSP -> OutputStage                                             |
  +----------------------------^----------------------------------------+
                               | TripleBuffer (lock-free, no allocation)
  +-- Solver thread -----------+----------------------------------------+
  |  NetworkSolver: GRM network of bodies, materials and couplings      |
  +----------------------------^----------------------------------------+
                               | ParameterSource
  +-- Message thread (UI) -----+----------------------------------------+
  |  Front panels, LFO cards, mixer, sequencer, presets, MIDI learn     |
  +---------------------------------------------------------------------+
```

The audio thread never allocates and never locks (checked by the test suite).

### Finding your way in the code

A folder is a subject, and a subject has the same name everywhere: the room is `src/core/room` (what computes it),
`src/models/room` (its data), `src/widgets/room` (what one sees of it) and `tests/cases/room` (what checks it).

| Folder of `src` | What it holds |
|---|---|
| `core` | the instrument: everything that is heard, and that a window never sees |
| `models` | plain data, one struct to a file, shared by all the others |
| `widgets` | the window: one widget to a file, and its `pages`, its `home`, the first `visit` |
| `style` | colours, brush strokes, icons; `style/bodies` draws each body |
| `light` | the sound read as light: petals, ornaments, colours of the pitches |
| `services` | what speaks to the network: the update check |

| Subject | What it is about |
|---|---|
| `engine` | the audio engine, its voices, the solver thread, what the sound costs |
| `modules` | a module, its parameters, the instrument it is given, who plays it |
| `bodies` | matter, vibrating modes, resonators, sympathy; `bodies/topologies` has a file for each body |
| `exciters` | what sets a body into motion: strike, pluck, bow, jet, reed, lips, voice, shake |
| `strings` | strings and what stops them; `strings/bridge`, and `strings/sympathetic` for tarab and chikari |
| `piano` | hammers, dampers, soundboard |
| `drums` | heads, shells, snares, jingles, the hand that strikes |
| `winds` | flutes, and how a voice is solved |
| `drones` | the notes a module holds under a melody, and what starts them |
| `player` | the one who plays: lungs, mouth, nose; `player/voice` for the vocal folds and the air of the mouth, `player/speech` for what the mouth is told to say, `player/spelling` for how French and English are read |
| `room` | reflections, reverberation; `room/absorption`, and `room/keys` for a room that changes with the key |
| `feel` | how the instrument listens: ears, energy, pulse, figures, pace; `feel/answer` is what it plays in return |
| `rolls` | phrases and piano rolls |
| `sequencer` | steps, patterns, quantising; `sequencer/tracks` |
| `scenes` | scenes, and the sound of each |
| `gestures` | LFOs, gestures and curves that move the knobs |
| `dice` | everything that is drawn at random |
| `midi` | keys, controllers, clocks, routes, MIDI Learn, mappings; `midi/lights`: the lights of the pads |
| `tuning` | scales, temperaments, tunings |
| `mix` | mixer, outputs, audio inputs |
| `recording` | takes of the master: written, listed, listened to, edited |
| `video` | films of the window; what each system does for them has a folder of its own |
| `projects` | presets, projects, sessions, the folders of the application |
| `simd` | the loops written for each processor |

In `models`, `window` is the state of the window and `light` that of the drawings. In `widgets`, `knobs` holds the
controls that every page shares, `shell` the desk, docks and dialogs, `keys` the keyboard, `pads` the drum pads.

In `tests`, `cases` checks the engine and `ui` opens the real window and plays it with a mouse and a keyboard; `cases/changes`
turns every knob under a ringing note and listens for clicks. `support` holds what they share.

**Where to begin**

* **A body**: its shape in `src/core/bodies/topologies`, declared in `TopologyRegistry`; its value at the end of
  `ModuleGeom`; what each knob means for it in `ModuleControls`; its drawing in `src/style/bodies`.
* **An exciter**: a class in `src/core/exciters`, declared in `ExciterRack`; its value at the end of `ExciterType`; its knobs in `ModuleControls`.
* **A knob**: at the end of `ParameterRegistry`, since sessions and MIDI Learn rely on the order; then `ModuleControls` says when it is heard.
* **A widget**: a file in the folder of its subject in `src/widgets`, made of the controls of `widgets/knobs` and the colours of `style`.
* **A test**: a file in `tests/cases`, added to `tests/main.cpp`; or in `tests/ui`, added to `tests/CMakeLists.txt`.

Files are included from `src`, as `"core/room/RoomDSP.h"`. A class has a file of its own, its name is unique, and a folder
holds forty files at most: past that it is several subjects (checked by the test `Folders`).

---

## Build Instructions

### Prerequisites

* **CMake 3.22+**
* **Git**
* A **C++17** compatible compiler:
  * Windows: **Visual Studio 2022** (Desktop development with C++) or MSVC Build Tools + Ninja
  * macOS: **Xcode 13+** / Clang
  * Linux: **GCC 9+** or **Clang 10+** (with ALSA, X11, and FreeType packages)

CMake automatically fetches [cppgrm](https://github.com/innermost47/cppgrm), [JUCE](https://juce.com), the CLAP extensions, [LAME](https://lame.sourceforge.io) and [Ableton Link 4.1.1](https://github.com/Ableton/link/tree/Link-4.1.1) with its Asio submodule. Only the Standalone and its Link integration test use the Link SDK.

### Windows (Visual Studio 2022)

```bat
git clone https://github.com/innermost47/grm-monolith.git
cd grm-monolith
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

### Linux & macOS

```sh
git clone https://github.com/innermost47/grm-monolith.git
cd grm-monolith
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### Build Artifacts

* **VST3**: `build/GrmMonolith_artefacts/Release/VST3/GRMi Monolith.vst3`
* **CLAP**: `build/GrmMonolith_artefacts/Release/CLAP/GRMi Monolith.clap`
* **LV2** (Linux): `build/GrmMonolith_artefacts/Release/LV2/GRMi Monolith.lv2`
* **Standalone**: `build/GrmMonolith_artefacts/Release/Standalone/GRMi Monolith.exe`

### Tests

```sh
cmake --build build --config Release --target GrmMonolithTests
build/tests/GrmMonolithTests_artefacts/Release/GrmMonolithTests --skip-golden  # run without local audio references
build/tests/GrmMonolithTests_artefacts/Release/GrmMonolithTests --record   # record new golden renders
```

The suite checks the bodies against their reference ratios, the GRM solution against the bodies' laws, the
exciters (pitch, sample-rate independence), sympathy (resonance, stability of every pair), the sequencer's
sample accuracy, scenes (bank, MIDI retriggering, Live launches and a sound per scene), the patterns of each track, the notes drawn at random, session save and reload, the
real-time path (no allocation, lock-free exchange), the room (reverberation time against Sabine, echo density,
materials, early reflections), the output stage (never full scale), the membrane's deep bass, the snare wires,
the shaker's grains, that every greyed knob is inaudible and every named one heard, user presets, the update
check, and golden renders of the whole engine. Golden renders are local (`tests/golden`, not versioned).

---

## License

The title is set in a SemiBold cut of [Quicksand](https://github.com/andrew-paglinawan/QuicksandFamily), renamed as its [Open Font License](assets/fonts/title-OFL.txt) asks.

This project is licensed under the **GNU Affero General Public License v3.0** (AGPL-3.0-or-later), matching the licensing of [cppgrm](https://github.com/innermost47/cppgrm) and [GRM Guitar](https://github.com/innermost47/grm-guitar-vst). See [LICENSE](LICENSE) for details.

Where the organs of the mouth go on some of its sounds (`src/core/player/speech/SpokenSounds.cpp`) was worked out from [BY2014](https://zenodo.org/records/154083), recordings of a speaker's articulators by Bocquelet, Hueber, Girin, Savariaux and Yvert (2016), under CC BY-SA 4.0, which allows such work to be released under the GPL version 3. That file is therefore under both the AGPL and the GPL version 3. None of the recordings are part of the program: it holds numbers, and no voice of anybody.

How common each sound of an invented tongue is (`src/core/rolls/tongue/SoundShares.cpp`) was counted in [PHOIBLE 2.0](https://phoible.org) (Moran and McCloy, 2019), and the shapes of its syllables and the place of its stress come from the counts of the [World Atlas of Language Structures](https://wals.info).

JUCE is subject to its own licensing terms (GPLv3 or commercial license from Raw Material Software).

MP3 files are made by [LAME](https://lame.sourceforge.io) 3.100, built from its own sources, unchanged, under the [GNU Library GPL](docs/licenses/LAME.txt) v2 or later.

[Ableton Link](https://github.com/Ableton/link/tree/Link-4.1.1#license) is copyright Ableton AG and is used under the GNU GPL v2 or later.
