# The bodies of the string instruments

A string alone hardly moves the air. It pushes a bridge, the bridge moves a table, and the table is what is heard. With
**Body** set on a keytracked string, that whole path is solved: nothing between the string and the ear is a filter, a
sample or a curve drawn by hand. With **No body**, the string is heard by a pickup, as before, and older sounds keep
theirs bit for bit.

Picking strings in the menu of a module builds the instrument: its strings as they were measured, the body they stand on,
what plucks them and where. Every size still turns afterwards, by its knob or by pulling the drawing. Every part can then be
replaced by the one of another instrument: see [Any part with any other](#any-part-with-any-other).

## What is solved

1. **The table** is a shallow shell of wood, stiffer along the grain, glued along an ellipse; or a stretched skin. Its
   motion is any mix of (1 − r²) Pᵢ(x) Pⱼ(y) up to degree 12, and its modes are the mixes whose bending, stretching and air
   balance their inertia (Rayleigh and Ritz, 91 motions). No mode shape is written beforehand. A domed table must stretch to
   bend: its forces in the plane of the wood follow from an Airy function, with a rim free to slide in that plane.
2. **The wall** of the bowl holds the rim but lets it turn a little: a long thin shell opposes 2βD, β⁴ = 3(1 − ν²)/(Rh)².
3. **The air** in the bowl is a spring under the modes that change its volume. A sound hole holds a plug of air as long as
   the wood is thick, plus 0.85 radius on each side.
4. **The bridge** is a plate of bone on two feet that bends between them, or a block. Table and bridge are joined where a
   push between them would not part them: each root of that equation is one mode of the body.
5. **What is lost** in the wood, in the bone and into the air gives each mode its decay.
6. **What is heard** is the pressure one metre away, thirty degrees off the axis, each point of the table with its own delay.
   Full scale is 1 Pa, the level sound level calibrators work at.

Sizes, stiffnesses, spring, frequencies and decays are relations of GRM networks, solved to a residual under one; a design
that does not close is refused. The strings of the module, the sympathetic ones and the rhythm ones stand on the same bridge.
The jawari pushes the body with the force of its contact.

| Body | Lowest modes solved (Hz) | What is published |
|---|---|---|
| Sitar | 413, 820, 1167, 1194, 1490 | Nothing on a sitar. Top plate of a veena: 351 Hz [1] |
| Tanpura | 304, 602, 807, 836 | Nothing |
| Sarod | 145, 385, 394, 464 | Nothing |
| Guitar | 109, 206, 347, 525 | 96 and 196 Hz [2], 102 and 214 Hz [3] |
| Guzheng | 57, 162, 254, 398 | Not compared yet |

## Sizes

| Quantity | Value | Origin |
|---|---|---|
| Sitar table | 34 cm wide, 7 mm thick, domed by 25 mm | Nine tablis drawn and measured by K. Janssens: 33 to 34.7 cm, 5 to 10 mm, 22.5 to 26.5 mm [4] |
| Sitar bridge | 7.7 cm wide, feet 2.9 cm long, 12 to 14 cm above the lower rim | Three of the same drawings [4] |
| Tanpura | table 41 cm, bowl 30 cm deep | T. Levy, male tanpura: tabli 37 to 45 cm, gourd 137 cm round [5] |
| Sarod | 25 cm wide | Metropolitan Museum, 500717 [6] |
| Tun, teak, western red cedar, paulownia, rosewood | density and modulus | The Wood Database [7] |
| Spruce, ratios across the grain and in shear | tables 4-3b, 5-1 and 5-3b | Wood Handbook [8] |
| Bone | 19.5 GPa, 1990 kg/m³ | 15 to 24 GPa along a bovine bone [9]; 1.99 g/cm³ [10] |
| Loss of the wood | 1/Q = 0.022 | Damping ratio of the lowest modes of a setar's table, 0.010 to 0.012 [11] |

### Estimates

Nobody has published them. They are reasonable, not measured: thickness of the bridge plates and their loss (fresh bone
loses 0.035 to 0.1 [9], a dried bridge less), stiffness of a dried gourd (1 GPa), how a tabli is sawn, thickness and dome of
a tanpura's table, tension of a sarod's skin, table of a guzheng. The braces of the guitar are identified: they bring its two
lowest modes between both published pairs. No other quantity was adjusted, and none by ear.

## The strings

With a string set, **Size**, **Thickness** and **Tension** in their usual place are the strings as measured. On a body, each
metal wire loses what its own metal and the air take from it, and nothing more: the body takes the rest. Its law is the one of
Valette and Cuesta, with the constants identified on a steel string by Issanchou et al. [12], solved for the diameter, the
density and the tension of that wire. **Loss** and **Brightness** leave it as it is in their usual place. Alone, both ends held
still, the four strings of the sitar would take this long to fall by 60 dB:

| Wire | Its lowest partial | Its partials near 3 kHz |
|---|---|---|
| Steel 0.30 mm, 196 Hz | 16 s | 2.4 s |
| Bronze 0.41 mm, 147 Hz | 27 s | 2.4 s |
| Bronze 0.56 mm, 110 Hz | 41 s | 1.5 s |
| Bronze 0.71 mm, 73 Hz | 64 s | 0.3 s |

Bronze and brass borrow the constants of steel (estimate). The strings of a guitar, a violin and a guzheng as built, whose
winding is not described, keep the usual law of the module. Strings of another matter follow the law above with what that
matter loses, given in the next part.

### The curve that each parda meets

The curve of a jawari was measured under an open string ([STR-11B](STR-11B.md)). A finger pulls the string down to its parda,
which ends 8 mm under it at two octaves once the bridge is finished (T. Marcotty [18]; 8 to 11 mm for K. Janssens [19]). So the
string leaves the bridge more steeply, further forward. On a plain parabola it would run out of curve twelve semitones up the
neck, and T. Marcotty writes that at this stage of the work the string is good on the first five pardas only. The maker then
files on, until it "gives an equally strong and colourful tone on every fret" [18]. B. Godden asks for the same tone all the way
up the frets too, and notes that the area of contact gets smaller as the pitch gets higher [18].

The same tone is the same figure at another scale. A string *r* times shorter, plucked by the same hand, keeps the same slope:
it has to meet a curve *r* times tighter, with *r* times less of it ahead. From one parda to the next, that is a single curve
whose slope grows as exp(*d* / 10.1 mm): the "exponentially inclined curve" that K. Janssens tells his readers to file [19]. It
takes 29.1 mm in front of the top, and a sitar's bridge is 25 to 30 mm wide [19]. Nothing had to be adjusted for these to agree.

The engine takes the stretch in front of each parda as a parabola, as the measured one. The rhythm strings, which are shorter
than the main one, follow the same rule. The open strings, and every string without a body, keep the measured curve.

### How finely the string is followed

At two octaves, the string wraps on 2.6 mm of bridge. Seventeen partials are heard there, too few to draw that: moved by so few
partials, the string hit the bridge with much more than what was touching it, and lost it all. The high notes were choked.
Whatever is stopped, the engine now follows 53 partials, with up to four steps in a sample to carry them. Those above 14 kHz
only meet the curve, and nobody hears them. A high note costs what a low one always did.

| What is left at two octaves (784 Hz), after | 20 ms | 50 ms | 100 ms | 200 ms |
|---|---|---|---|---|
| 17 partials | −2.4 dB | −12.1 dB | −15.2 dB | −18.4 dB |
| 53 partials, three steps | −0.6 dB | −2.4 dB | −5.3 dB | −8.9 dB |
| 300 partials, 800 kHz | −0.6 dB | −2.0 dB | −5.0 dB | −8.3 dB |

With hundreds of partials, a contact that bounces and one that does not lose the same, as Issanchou et al. found on a tanpura's
bridge [20]. Half a second after the pluck, the notes of the factory sitar from C4 to C5 are 10 dB louder than they were.

### Where the hand plucks

| Strings | Place, from the bridge | Origin |
|---|---|---|
| Guitar | 0.20 of the open string | The sound hole ends there, the hand stays between it and the bridge [13] |
| Sitar | 0.17 | Estimate: the thumb rests at the end of the neck [14], 19 to 21 cm from the bridge [4], the finger a little nearer |
| Tanpura | 0.30 | Woodhouse, Euphonics 12.3 [15] |
| Guzheng | 0.143 | A seventh of the string [16] |
| Sarod | 0.12 | By ear |

On a body, that place is a place on the open string: when the other hand stops the string, the plucking hand stays where it
is and the string gets shorter under it.

## Any part with any other

Strings, matter of the strings, body, table, bridge and gesture are chosen apart. No combination is refused: the network solves
the one it is given, and what does not work well in wood does not work well here either. A heavy piano hammer on a light nylon
string stays on it, chokes it, and leaves the body to answer alone.

### The matter of the strings

Another matter keeps the pull and the mass of each string, and its diameter follows: that is how a maker replaces a steel string
by a gut one on a body built for that pull. Its stiffness and its losses are then those of its matter and of its new diameter.

| Matter | Density, modulus | Loss when it bends | Origin |
|---|---|---|---|
| Nylon | 1140 kg/m³, 3 GPa | 0.04 | Woodhouse, a range of nylon strings [26] |
| Gut | 1310 kg/m³, 6.0 GPa | that of nylon | 1283 to 1329 kg/m³ [27]; 5.5 to 6.5 GPa, much the same at any stress [28]; it dies about as fast as nylon [26] |
| Silk | 1340 kg/m³, 5.5 GPa | that of nylon (estimate) | 1300 to 1380 kg/m³, 5 to 6 GPa [29] |
| Wood | see the bodies | 0.02 | The order of what a table loses (estimate) |
| Glass | 2500 kg/m³, 72 GPa | 0.001 | Estimate |

### The bridges

| Bridge | What is taken | Origin |
|---|---|---|
| Violin | Maple, 47.1 mm wide, 36.8 mm high, 4.5 mm thick at the feet and 1.5 at the top | A bridge measured before it was modelled [30] |
| | It bends at its waist, first near 3 kHz on hard ground: the modulus of the plate follows from it | [31], [32] |
| | A third of it is cut out | Estimate |
| Piano | A beam of maple glued all along, 3.5 cm high and 3 cm wide, 10 cm of it under the strings | 3 to 4 cm high, 2.5 to 3.5 cm wide on a grand piano [33]; the length is an estimate |

With a body, the bridge says what the string meets: the curve of a jawari on a sitar's, that curve and its thread on a tanpura's,
a flat edge on the others. Sitar strings on a guitar as built therefore ring like those of a guitar; they buzz again on the
bridge of a sitar. The top can still be chosen apart, on the page of the strings.

### The tables of skin

A table can be of goatskin or of snakeskin, on any body. A skin is stretched: it has a tension, no arch and no braces. A python's
is 0.5 to 0.6 mm thick on an erhu [34]. Nobody has published the density nor the modulus of a dried one: it borrows those of the
goatskin (estimate). A wooden table on a body made for a skin is as thick for its width as a sitar's.

### The sarod

Its eleven sympathetic strings (nine to eleven on most, fifteen on Ali Akbar Khan's [35]) and its rhythm strings are 70 cm long,
as the others. No gauge was found for the sympathetic ones: they keep the sitar's 0.23 mm (estimate). As on the sitar, the keys
below the lowest string of the melody are free: they pluck the rhythm strings, and the sympathetic ones when **Keys pluck** is
lit.

### Thrown by dice

The dice draw the six parts at once, and the tool that plucks or strikes. They keep to what strings are really made of; the rest
of the list stays in the menu.

## What the drawing shows

Every string that sounds is drawn where it lies, and moves as much as the engine hears it, from its bridge to the finger that
stops it. Beyond the finger it holds still. The veins of the wood, or rings on a skin, are pushed aside where the table stands
high: the table swings in the solved modes that the partials of the moment wake, only slowed down for the eye. The number and
the width of the veins are a look, not a measure.

Seen from the front with the neck up, from one end of the bridge (-1) to the other (1):

| Strings | Where they cross their bridge | Origin |
|---|---|---|
| Sitar, played, bass first | -0.46, -0.25, -0.02, 0.26: the room at the right of the main string is left to pull it | Measured on a photograph [21]; the same order in words [23] |
| Sitar, rhythm | -0.65, -0.77, -0.84 | The same photograph [21] |
| Sitar, sympathetic | on their small bridge, the longest at the right | The same photograph [21] |
| Tanpura | low Sa of bronze at the left, two Sa of steel, Pa of brass at the right | Photograph of its bridge [22] |
| Guitar | 11.8 mm between two strings | Yamaha C40 [24]; gauges of a set of nylon strings, winding included [25] |
| Guzheng | each on a bridge of its own, as far from the end as its string is long | The lengths solved for its strings |

Estimates: the sarod, the violin, the harp, the length of a guitar's saddle, and how the strings of a tanpura and of a guitar
come together at the neck. The pins of the rhythm strings are drawn where the network puts them, a third and two thirds of the
way up; on the photograph they seem to stand further, near 0.57 and 0.83 of the string, its perspective not corrected.

## The sitar

The former factory sound had a string three times too thick and twenty times too tight for a sitar: it moved too little to
touch its jawari, so its brightness came from the pickup of its sympathetic strings. It is kept as **Electric Sitar**, which
it is. On its own strings, plucked with 6 N of force and heard through the body, middle C blooms: its spectral centroid climbs
from 1.0 kHz in the first 80 ms to 1.5 kHz in the next half second (1.8 kHz with the sympathetic strings off), and is still at
1.4 kHz a second later. The sympathetic strings are heard through the table.

Plucking at a node does not silence the partial that has its node there, on a tanpura or a sitar: the bridge makes it again.
Raman heard it on a tanpura in 1921, and Siddiq finds the same on a sitar [17].

## Checks

`StringBody` compares the solver with plates whose modes are known (glued and hinged discs), checks that the modes of the
whole add up to the compliance of table and bridge one after the other, that a thicker, smaller or more domed table is higher
and a heavier bridge or a bigger bowl lower, that every corner of the knobs is a body, that a string which only answers by
sympathy is heard through its body, and that the plucking hand stays in place. `Light` checks that the light follows what the
body sends, `StringLight` that each string is lit by its own sound alone, over the length that sounds. `KnobTurn` turns every
size under a held note without a click. `BodyUi` pulls every handle of the drawing, and checks that nothing moves but the
string that sounds, up to the finger, and the wood inside its rim.
`AssemblyUi` builds instruments part by part and at random, listens to each, and checks that those plucked are in tune.
`StringSustain` compares the loss of a wire with the published law, checks that the curve fits on a real bridge, follows the same
pluck with the engine and with hundreds of partials at four places of the neck, and listens to the factory sitar ring.

## Sources

1. S. Chauhan, P. Singru, R. Vathsan, 2024, https://doi.org/10.21595/jme.2023.23505
2. University of New South Wales, https://www.phys.unsw.edu.au/music/guitaracoustics/modes.html
3. O. Christensen, B. B. Vistisen, "Simple model for low-frequency guitar function", JASA 68, 1980
4. K. Janssens, Sitar Factory, https://www.sitarfactory.be/projects/tabli-info/
5. T. Levy, https://www.tosslevy.nl/tanpura/the-construction-of-a-tanpura/the-construction-of-a-tanpura-2/
6. https://www.metmuseum.org/art/collection/search/500717
7. https://www.wood-database.com/australian-red-cedar/ (tun), https://www.wood-database.com/teak/ ,
   https://www.wood-database.com/western-red-cedar/ , https://www.wood-database.com/paulownia/ ,
   https://www.wood-database.com/east-indian-rosewood/
8. Forest Products Laboratory, FPL-GTR-282, https://research.fs.usda.gov/download/treesearch/62244.pdf . Woods it does not
   list borrow the ratios of the nearest one it does.
9. A. A. Abdel-Wahab, K. Alam, V. V. Silberschmidt, Journal of the Mechanical Behavior of Biomedical Materials 4(5), 2011,
   https://repository.lboro.ac.uk/articles/Analysis_of_anisotropic_viscoelastoplastic_properties_of_cortical_bone_tissues/9572393/files/17206439.pdf
10. Summary table, https://pmc.ncbi.nlm.nih.gov/articles/PMC3997175/table/T1
11. S. Pedrammehr et al., Journal of Vibroengineering 20(7), 2018, https://doi.org/10.21595/jve.2018.19505
12. C. Issanchou, S. Bilbao, J.-L. Le Carrou, C. Touzé, O. Doaré, Journal of Sound and Vibration, 2017, equation 12 and
    section 4.2, https://perso.ensta-paris.fr/~doare/files/issanchou_jsv2017.pdf
13. https://exchanges.warwick.ac.uk/index.php/exchanges/article/download/101/98/334
14. https://ipassio.com/wiki/musical-instruments/string/sitar
15. J. Woodhouse, https://euphonics.org/12-3-getting-a-buzz/
16. Zhang et al., https://arxiv.org/abs/1910.05447
17. S. Siddiq, Archives of Acoustics, 2012, https://journals.pan.pl//Content/101574/PDF/10_paper.pdf
18. B. Godden, "How to do Sitar and Tamboura Jawari", and T. Marcotty, "Djovari: Giving Life to the Sitar", in one text,
    https://pdfcoffee.com/sitar-jawari-pdf-free.html
19. K. Janssens, Sitar Factory, https://www.sitarfactory.be/maintenance/jawari/
20. C. Issanchou, V. Acary, F. Pérignon, C. Touzé, J.-L. Le Carrou, JASA 143, 2018,
    https://perso.ensta-paris.fr/~touze/PDF/2018_NonSmoothString_JASA.pdf
21. https://commons.wikimedia.org/wiki/File:Sitar3.jpg
22. https://commons.wikimedia.org/wiki/File:Dsc01727du.jpg
23. https://spkacademy.org/blog/sitar-tuning-101
24. https://ca.yamaha.com/en/products/musical_instruments/guitars_basses/cl_guitars/cg_cgx/specs.html
25. https://www.stewmac.com/strings-and-accessories/strings/acoustic-guitar-strings/daddario-pro-arte-composite-classical-guitar-strings
26. J. Woodhouse, https://euphonics.org/7-2-2-the-damping-criterion-for-string-selection/
27. N. Lynch-Aird, J. Woodhouse, Materials 16(15), 2023, table 1, https://pmc.ncbi.nlm.nih.gov/articles/PMC10419811/
28. N. Lynch-Aird, J. Woodhouse, Materials 11(11), 2018, https://www.mdpi.com/1996-1944/11/11/2160
29. IRCAM, Modalys, https://support.ircam.fr/docs/Modalys/3.6/Objects/ObjectProperties/object_properties_material.html
30. R. Kabala, B. Niewczyk, B. Gapinski, Vibrations in Physical Systems 29, 2018,
    https://yadda.icm.edu.pl/baztech/element/bwmeta1.element.baztech-91018995-f8d0-4e1d-9e56-0bb737a7a8d8/c/Kabala_Niewczyk_Gapinski_Violin_29_2018.pdf
31. J. Woodhouse, https://engweb.swan.ac.uk/~adhikaris/BmUSD06/Presentations/JWoodhouse.pdf
32. J. McLennan, thesis, https://newt.phys.unsw.edu.au/music/people/mclennan/McLennanThesisComplete.pdf
33. K. Ege, X. Boutillon, 2013, https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Ege2013.pdf
34. https://webbut.unitbv.ro/index.php/Series_II/article/download/2840/2523
35. https://en.wikipedia.org/wiki/Sarod
