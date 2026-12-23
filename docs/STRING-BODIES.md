# The bodies of the string instruments

A string alone hardly moves the air. It pushes a bridge, the bridge moves a table, and the table is what is heard. With
**Body** set on a keytracked string, that whole path is solved: nothing between the string and the ear is a filter, a
sample or a curve drawn by hand. With **No body**, the string is heard by a pickup, as before, and older sounds keep
theirs bit for bit.

Picking strings in the menu of a module builds the instrument: its strings as they were measured, the body they stand on,
what plucks them and where. Every size still turns afterwards, by its knob or by pulling the drawing.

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

With a string set, **Size**, **Thickness** and **Tension** in their usual place are the strings as measured. The losses in
their usual place are those of a metal wire in the air. The law of Valette and Cuesta, with the constants identified on a
steel string by Issanchou et al. [12], gives for the lowest partial and the slope that follows:

| Wire | 1/Q at the lowest partial | Slope |
|---|---|---|
| Sitar, steel 0.30 mm | 5.6e-4 | −0.2 |
| Sitar, bronze 0.41 and 0.56 mm | 4.7e-4, 3.8e-4 | −0.1, 0.0 |
| Tanpura, steel 0.50 mm | 4.5e-4 | −0.1 |

**Loss** starts at 5e-4 and **Brightness** at 0. Nylon loses more than that: its own law is still to be added.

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

## The sitar

The former factory sound had a string three times too thick and twenty times too tight for a sitar: it moved too little to
touch its jawari, so its brightness came from the pickup of its sympathetic strings. It is kept as **Electric Sitar**, which
it is. On its own strings, plucked with 6 N of force and heard through the body, middle C blooms: its spectral centroid climbs
from 1.0 kHz in the first 80 ms to 1.4 kHz in the next half second (1.8 kHz with the sympathetic strings off), then falls back
to 1.0 kHz. The sympathetic strings are heard through the table.

Plucking at a node does not silence the partial that has its node there, on a tanpura or a sitar: the bridge makes it again.
Raman heard it on a tanpura in 1921, and Siddiq finds the same on a sitar [17].

## Checks

`StringBody` compares the solver with plates whose modes are known (glued and hinged discs), checks that the modes of the
whole add up to the compliance of table and bridge one after the other, that a thicker, smaller or more domed table is higher
and a heavier bridge or a bigger bowl lower, that every corner of the knobs is a body, that a string which only answers by
sympathy is heard through its body, and that the plucking hand stays in place. `Light` checks that the light follows what the
body sends. `KnobTurn` turns every size under a held note without a click. `BodyUi` pulls every handle of the drawing.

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
