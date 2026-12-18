# STR-06 — Shared bridge and ribbed soundboard

## Physical reference

[Ege and Boutillon, ISMA 2010, pp. 5–7](https://acoustics.asn.au/conference_proceedings/ICA2010/cdrom-ISMA2010/papers/p5.pdf#page=5)
give dimensions, mass, mean loss, spacing, measurement band and a synthesis
point. These upright data are a surrogate for the unidentified Parlour
soundboard. The published rectangular approximation has simple supports.
The low-frequency spacing of 19.5 Hz, area S and the asymptotic relation
n = S/(2 √(D/ρh)) constrain the effective rigidity per unit surface density
in cppgrm. The measured mean loss factor 0.02 sets amplitude loss π f η.
The model retains 49 modes below 1.1 kHz.

From 1.1 to 2.5 kHz, the model uses the reported 128 mm rib spacing,
550 mm span and 8 mm thickness of bay 2–3. The GRM relates orthotropic
rigidities to Sitka spruce properties from [Boutillon and Ege, JSV 332,
table 1](https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Boutillon2013.pdf).
The simply supported bay contributes 11 modes. Its projected port uses
the same fractional coordinates (4/5, 5/6) as the low board. This last
choice and the continuation of mean loss are approximations. The
frequency band is restricted to that of the source measurements.
Individual contact locations, rib profiles, multiple bays and lateral
admittance cannot be identified from these inputs. The resistive unison
model remains in use above the band. No independent room send or
soundboard radiation is mixed in here.

## Energy exchange

Each enabled piano module has its own persistent board. Keyboard, pedal
and sequencer notes share one vertical junction until release. Removing
a damper from an unplayed string is a separate issue for STR-08. Contacts
with a curved sitar bridge require a nonlinear gap law and remain in STR-11.

For each retained string mode the centered displacement is scaled by
2 √M sin(ω dt/2)/dt. Together with the corresponding velocity scaled by
√M cos(ω dt/2), this gives the discrete free oscillator energy. The
alternating sign of the fixed-end slope is retained. The squared force
coefficient is 2γ/Y so that a resistive load of mobility Y recovers the
weak-loss rate γ from STR-05. The shared component is removed from the
local decay and its original damper is disabled for these modes.

In normalized coordinates x for strings and v for board velocities, the
junction obeys dx/dt = −k (aᵀv), dv/dt = a (kᵀx), where a is the vector
of board mode shapes divided by square root of modal mass. The cross terms
cancel in the energy derivative. SharedBridge applies implicit midpoint
to this skew system, eliminating the two scalar projections analytically.
The denominator 1 + (dt/2)² ||a||² ||k||² is positive. Each board mode
propagates separately by rotation and exponential decay. This is a reduced
split integration, with no nonlinear friction or guessed feedback gain.

## Tests

PianoBenchmark checks signal transfer in each direction between C4 and C5,
energy before and after each exchange and state reset at 44.1/48/96 kHz.
These checks cover the junction in isolation. On 88 sustained notes the
local Release ratios without/with Room Key were 1.831/2.566 for one
module and 10.148/13.745 for four. No playback allocations were detected.
Voice storage is 689280 bytes per slot. This load exceeds real time.

La Valse d'Amélie uses the previous MIDI and dry stem protocol. RMS is
−51.922513 dBFS, high-band ratio −34.305816 dB, listening gain +34.104 dB.
The matched 57–62 s A/B measures −12.900 dBFS RMS. All [528 cases](str-06-baseline.csv)
are finite. The velocity-80 attack energy range is 47.11 dB.
