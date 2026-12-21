# Sitar | Chikari geometry and playing

SITAR-01 prepares open strings on the GRM solver thread. SITAR-02 adds
individual resonators, mizrab excitation and a shared bridge. The Tarab
pickup can remain off.

## Playing the rhythm strings

Select Sitar in the Body string set, open Chikari and enable it for the
desired module. It defaults to off. Set Sa and the raga in Tarab.
Pitch bends and melody slides leave these open strings in tune.

| Key | MIDI | Action |
|---|---:|---|
| C1 | 36 | Sweep from upper Sa toward lower Pa |
| C#1 | 37 | Reverse the sweep |
| D1 | 38 | Lower Pa if included and present in the raga |
| E1 | 40 | Sa |
| F1 | 41 | Upper Sa |

[KKSongs](https://kksongs.org/sitar/bol_techniques.html) describes the
chik stroke. The keyboard mapping and velocity response are performance
choices. Soft sweeps catch only the outer Sa. Each deeper wire subtracts
one equal share of the velocity range. Direct keys bypass this reduction.
The GRM solves crossing rates from intervals of 5 to 12.5 ms, using
[Freire et al., SMC 2018, table 6](https://musica.ufmg.br/lapis/wp-content/uploads/sites/9/2019/04/Freire-et-al-smc2018.pdf)
as a guitar strumming proxy. Sitar crossing times and lateral spacing
remain unmeasured in this model.

## Physical layout

The [Musée de la musique catalogue](https://mimo-international.com/mimo/detailstatic.aspx?RSC_BASE=IFD&RSC_DOCID=OAI_CIMU_ALOES_0156115&TITLE=%2Fabout-mimo.aspx&_lg=eu-ES)
describes two rhythmic strings supported by small vertical bone nuts.
They run above the frets to the main bridge. The sympathetic strings
run underneath. The [seven-string tuning guide](https://kksongs.org/sitar/sitar_tuning.html)
places the lower Pa on string 5 and the two open Sa strings on 6 and 7.
The [SPK Academy six-string layout](https://www.spkacademy.org/blog/sitar-tuning-101)
also has two Sa strings, with different string numbers.

The [Sitar Factory wire chart](https://www.sitarfactory.be/fotos/Repairs%26Maintenance/Maintenance/SITARINFOSnarenEN.pdf)
marks standard gauges in blue. The design uses the steel PANCHAM and
CIKARI entries. The reference Sa is MIDI 62, shared with the Tarab editor.

| Wire | Role | Reference MIDI | Diameter | Termination |
|---|---|---:|---:|---|
| 5 | Optional lower Pa | 57 | 0.28 mm | Full 910 mm scale |
| 6 | Chikari Sa | 62 | 0.23 mm | Individual pin |
| 7 | Chikari upper Sa | 74 | 0.23 mm | Individual pin |

Monolith leaves string 5 out when the selected raga omits Pa. This is
a preset convention. Players may choose other tunings. The two Sa wires
follow the selected tonic independently of pinned or muted Tarab notes.

## Solved quantities and assumptions

The network shared with [Tarab](SYM-RAGA.md) solves linear density μ,
length L, tension T, moving mass μL, stiffness B and bridge reaction
coefficient for each open wire. It uses the [existing sitar scale](STR-11A.md)
and the steel properties in MaterialLibrary. The tuning equation is
T/μ = (2Lf)². For the two unmeasured pin locations the design assumes
equal tensile stress to the open steel melody string at reference tuning.
With a common density this fixes T/μ. The two lengths follow from the
network. The octave wire has half the speaking length of the lower Sa.
Changing Sa retunes the wire at fixed length, so tension scales with f².

At reference tuning the Chikari regression test produces the following
model predictions. The lengths of wires 6 and 7 are inferred.

| Wire | Frequency (Hz) | Speaking length (mm) | Tension (N) |
|---|---:|---:|---:|
| 5 | 220.00 | 910.00 | 77.49 |
| 6 | 293.66 | 607.35 | 41.50 |
| 7 | 587.33 | 303.68 | 41.50 |

The pin positions are estimates. Pitch alone cannot identify both length
and tension. A measured bridge-to-pin distance per wire would remove the
equal-stress assumption. Extreme virtual tunings do not model breakage.
Lateral spacing and mizrab contact remain outside this geometry test.

Run the Chikari, Tarab and Meend cases together to check tuning, fixed
stops, raga selection, sympathetic response and keyboard independence.
