# STR-11B | Guitar and jawari bridges

### Adjustable curvature

On a keytracked String, select Sitar or a bridge with jawari under
Body. The String row replaces Snares. With Lips, select the String
tab in that row. Jawari multiplies the parabola coefficient from the
study below. At a fixed distance from the tangent the GRM solves
a clearance proportional to this multiplier. Lower values flatten
the bridge, bringing it closer to the resting wire. The four
unilateral constraints act only when the moving wire reaches them.

The centre (1×) restores the reference geometry. The limits ⅛× and
8× are creative controls. Neither endpoint represents a measured
tanpura. With the optional thread off, the string and its tangent stay fixed.
Use the same MIDI with
`--string-profile sitar-flat`, `sitar` and `sitar-steep` to compare.

The 48 kHz Valse benchmark used the same 1,147 notes at each setting.
RMS and the fraction of energy above 2 kHz are measured before the
listening gain. The 1× WAV matches the original STR-11B sitar SHA-256.

| Curvature | RMS (dBFS) | Above 2 kHz (dB) | Listening gain (dB) |
| --- | ---: | ---: | ---: |
| 1× | −39.18 | −14.34 | +23.225 |
| ⅛× | −40.17 | −11.13 | +22.062 |
| 8× | −38.97 | −22.22 | +23.309 |

The local comparison uses seconds 57–62 in table order, with short
fades and equal RMS. These are digital measurements of this performance.

### Optional cotton thread (jīvā)

In **Body → Strings**, choose **Jawari - Jiva 5 mm** as a starting point.
The position runs from 4 to 8 mm from the fixed end in 1 mm steps.
The thread only acts on bridges with jawari, including the hybrid guitar.
On Auto, Tanpura with Follow uses 5 mm. Other sets and explicit bridge
overrides use no thread on Auto. Piano takes priority.

[A Real-Time Synthesis Oriented Tanpura Model, DAFx-16](https://pure.qub.ac.uk/files/94023894/25_DAFx_16_paper_08_PN.pdf)
models continuous cotton contact with a spring and damper (Eq. 7).
Table 1 gives the C3 simulation values used here. The bridge centre is
10 mm from the fixed end. The thread spans 1.2 mm, with stiffness
120,000 N/m and damping 1.2 kg/s. These are empirical simulation inputs.
The damping follows the table explicitly, since the prose formula on
the same page gives a different value. Figure 6 uses a 5 mm position.

Monolith retains its parabolic bridge and assumes a resting wire tangent
at the bridge centre. For curvature coefficient a and thread position x,
the GRM solves the loaded height above the local surface as
h = a (0.010 − x)² in SI units. At 1× and 5 mm this gives 14.44 µm.
This is a geometric inference. The free cotton diameter and static preload
are unknown. Motion is measured about that equilibrium. The four barrier
samples now include the tangent, which can move relative to the fixed end.

The modal row c averages the sine shapes over the thread width.
With displacement y = c·q, time step dt and adjacent samples + and −,
the thread force is −k(y+ + y−)/2 − r(y+ − y−)/(2 dt).
Eliminating this single force gives a rank-one correction to both the
free motion and the bridge contact matrix. The audio thread uses the
fixed-size reduction. StringBridgeTest checks it against the full cppgrm
network for all active sets. The energy diagnostic includes the half-step
spring energy k(y[n]² + y[n−1]²)/4.

### Tanpura and free decay

The GRM retunes the nearest open string at its full length. This virtual
instrument combines [Pyramid 706/4 gauges](https://www.thomann.co.uk/pyramid_706_4_tanpura_strings_gents.htm)
(brass for bass and Pa, steel for both Sa), a [101 cm male scale](https://www.tosslevy.nl/tanpura/tanpura-strings/tanpura-strings-2/)
and [C2 G2 C3 C3 tuning](https://tanpura.online/articles/tanpura-tuning/).
As in STR-11A, the selected material controls the equivalent cylinder.
Automatic selection picks one wire at a time. Both unisons are selectable.

Threaded strings use DAFx-16 Eq. 3 and Table 1 for free decay scaled by
Loss and Brightness. The 20 kHz band is also limited by the sample rate
and 266 modal slots, twice the C3 budget from Fig. 9. The higher modes'
compliances at the fundamental combine in series with the cotton. The
first-order tuning correction offsets the added support stiffness while
preserving pitch modulation from the bridge. With Pluck and a thread,
Damper up to its factory position leaves the string ringing after note-off.
Above this it increases linearly to a full mute.

At 48 kHz and fixed 1× curvature on the sitar set, MIDI 38, 45, 50 and
55 were held four seconds each at velocity 85. The RMS from 3 to 3.5 s
relative to the first half second changed from −32.33, −39.10, −54.08,
−95.92 dB to −17.85, −18.20, −21.40, −32.69 dB respectively. The
StringBridge test compares held and released keys after 125 ms.
The tanpura benchmark uses Finger pad and a pluck at 30% of the length
as in [Woodhouse, Euphonics 12.3, Sound 2](https://euphonics.org/12-3-getting-a-buzz/).
A measured tanpura body is still absent.

Select a keytracked String, open **Body**, then choose the set, wire and
bridge. The default follows the set. Classical guitar adds a moving plate
and cavity. Sitar adds a curved unilateral contact. Fixed bridge disables
both. Guitar with jawari combines them on any keytracked string. Strike
with Piano above zero continues to use the piano scale and soundboard.

## Acoustic design

The low-frequency guitar uses [Christensen and Vistisen (1980)](https://doi.org/10.1121/1.384814),
[Eqs. 6 and 11, Fig. 5 and p. 763](https://www.iuliusguitars.com/wp-content/uploads/2025/03/Christensen_Simple_model_low_frequency_1980.pdf).
The velocity data give poles at 102 and 214 Hz, with quality factors 29
and 25.8, and a Helmholtz zero at 124 Hz. The 80 g effective mass and
550 cm² piston area are the paper's worked example. The measured mass
range on four guitars was 60–110 g. The design combines these observations,
so it does not identify a particular guitar.

StringBridgeSolver constructs two positive mobility residues in cppgrm.
They sum to one, with A₋ f₊² + A₊ f₋² = fH². For each pole the mechanical
port is √(A / M) and the amplitude loss is π f / Q. The radiation port
multiplies the mechanical port by ρ S f² / (4π r (f² − fH²)), including
the relative sign of the air flow. The one-metre pressure reference and
dry air density follow the existing room and soundboard conventions.
This is a low-frequency model. The same two degrees of freedom receive
higher partials, where they cannot represent the actual plate modes.

The wire reaction is tension times modal slope, normalized by the energy
coordinate of the oscillator. A doublet shares its shape weight equally.
The midpoint junction from [STR-06](STR-06.md) exchanges motion with all
attached wires. The guitar signal joins the pickup upstream of the room.

## Curved contact

[Vyasarayani et al. (2009)](https://doi.org/10.1121/1.3123403) give a
parabola with base B = 300 mm, height h = 13 mm, apex at 150 mm, right
edge at 173 mm and far end at L = 1060 mm. The GRM solves the static
tangent x = L (1 − √(1 − B/L)). This leaves 10.55223 mm of exposed bridge.
The gap at distance d beyond the tangent is 4 h d² / B². At the edge
it reaches 64.3353 µm. Without a body, the measured open-string profile
remains fixed as the speaking length changes. On a body, each parda meets
its own stretch of the curve ([STRING-BODIES](STRING-BODIES.md)). Moving
tangency under lateral bends is outside this model.

The rigid obstacle uses the Signorini condition described in
[Issanchou et al. (2018)](https://doi.org/10.1121/1.5039740). Monolith
uses a position projection in its existing modal coordinates. Four
equally spaced samples of the exposed lip and the 32-mode budget are
numerical approximations. Samples beyond the vibrating segment are
excluded. There is no inferred contact stiffness, restitution coefficient
or material for the bridge.

With C the normalized shape matrix, gaps g and free displacement q,
the network requires q′ = q + Cᵀ λ, g + C q′ ≥ 0, λ ≥ 0 and zero product
of each reaction and its gap. The real-time reduction eliminates q′
and solves the active rows of C Cᵀ with a bounded search. A moving
support can put the previous endpoint inside the curve. In that case
the constraint permits its existing penetration for that step to avoid
injecting energy. During an ordinary free step, each active row does
nonpositive work against the previous feasible displacement. This model
has a single contact plane. It does not simulate friction, detailed
surface compliance or a second set of sympathetic strings.

## Checks and reproducible listening

StringBridge checks the geometry, radiation, antiresonance, routing and
the real-time reduction against a separate cppgrm network across all 16
contact subsets. The impulse tests use MIDI 21, 55, 60 and 108 at 44.1,
48 and 96 kHz with and without doublets. Over 4096 samples the energy of
two wires plus bridge never exceeded the initial energy within 10⁻⁶.
There were zero tracked heap allocations in the tested audio paths.
GrmStringBridgeUiTests checks menu gestures, stored wire selection, the
piano switches, text bounds and keytrack visibility in the JUCE editor.

Use the [STR-01 protocol](STR-01.md) with the same MIDI and
`--string-profile guitar` or `--string-profile sitar`. All files contain
1,147 note attacks. RMS and high-band share were computed before applying
the listening gain. The comparison excerpt uses seconds 57–62 per file,
matched RMS and a half-second silent separator.

| Profile | RMS dBFS | Share above 2 kHz, dB | Listening gain, dB |
| --- | ---: | ---: | ---: |
| Piano, both versions | −29.496 | −23.190 | +13.425 |
| Guitar STR-11A | −38.963 | −22.209 | +23.058 |
| Guitar STR-11B | −39.273 | −21.931 | +23.344 |
| Sitar STR-11A | −38.964 | −22.161 | +23.309 |
| Sitar STR-11B | −39.178 | −14.335 | +23.225 |

The piano WAV is byte-identical to STR-11A. The 7.83 dB change in sitar
high-band share quantifies the spectral change on this performance.
An acoustic match would require a paired recording and geometry.
