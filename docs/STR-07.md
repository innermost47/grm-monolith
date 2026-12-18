# STR-07 — Moving felt hammer

## Physical inputs

[Stulov, hammer testing, eq. 6 and section 9, eqs. 12–16](https://www.ioc.ee/~stulov/actaa2005.pdf#page=17)
reports fits for a complete set of unvoiced Abel wool felt hammers.
HammerSolver solves mass, power, hereditary amplitude, relaxation time
and compression coefficient with cppgrm for each one-based key. Mass and
time are converted from g and µs to SI. Compression stays in mm because
the coefficient is in N/mm^p. The polynomial fits are used directly,
including their small endpoint differences from the rounded ranges.
No fit uncertainties are available. These are bench measurements on a
different action, with test velocities of about 0.5–0.85 m/s. Applying
them at playing speeds and to a moving string surface is an extrapolation.

[Hall, complications in hammer-string interaction](https://www.speech.kth.se/music/5_lectures/hall/complica.html)
discusses 5–10 mm contact widths. The model uses the 5 mm example, clipped
symmetrically by the nearer support. Integrating a sine mode over this
uniform patch multiplies its point drive by sinc(nπ width/(2L)).
The existing strike position and the solved course size set the surface.
Felt compression uses the mean string displacement. The reaction is
shared equally between members. Independent contact gaps within a course
are not identified by the measurements.

The Force scale is a control convention. At full MIDI velocity its
default corresponds to the 2.1 m/s Disklavier measurement in [Bensa et al.](https://www.math.kent.edu/~zheng/62262/piano_2.pdf#page=8)
and its upper limit to a 5.792 m/s example from [Goebl and Bresin](https://iwk.mdw.ac.at/goebl/papers/Goebl-Bresin_JASA2003_reproAccuracy.pdf#page=5).
A power curve through these points and a linear velocity factor avoid
a dead zone. Hardness at center selects the matching hammer. Turning it
interpolates toward the first or last felt fit, preserving mass. This is
a material variation within the measured set, not a second measured
family or a physical calibration of the MIDI controller.

## Audio integration

For x in mm let u = max(x,0)^p. The state z follows τ dz/dt = u − z and
F = max(0, F₀ (u − ε z)). The implementation integrates z analytically
for linearly interpolated u. At each step the bank supplies displacement,
free velocity and force admittance including unison coupling. Eliminating
both accelerations leaves x + compliance F(x) = free compression. For
positive compression the residual increases strictly. A 36-step bounded
bisection gives a relative interval width of 2⁻³⁶, without allocating a
network in the callback. A separate cppgrm contact solve checks this
reduction at first impact. The moving mass can separate and recontact.
Free withdrawal uses standard gravity and the [Kawai grand regulation
manual, p. 20](https://kawaius.com/wp-content/uploads/2019/04/Kawai-Grand-Piano-Regulation-Manual.pdf#page=20)
15 mm checking distance. Shank flexibility and the escapement mechanism
are outside this reduction. Repeated notes preserve the string state.

At Piano zero the existing generic pulse remains active. Intermediate
values blend the two drives and account for the pulse in the free surface
motion. Only the full profile is a purely mechanical hammer.

## Checks

PianoBenchmark checks first-contact force against cppgrm for 88 keys at
44.1/48/96 kHz. At two speeds each hammer must rebound, reach check,
do positive compression-cycle work and exert only finite nonnegative
forces. Peak force must increase with speed. The isolated modal test
integrates the contact patch independently. LevelCalibration at MIDI 48,
default Force and full velocity measures −6.9 dBFS peak and −20.6 dBFS RMS.

All [528 cases](str-07-baseline.csv) are finite. Attack energy range at
velocity 80 falls from 47.11 to 16.68 dB. La Valse now gives −29.708756
dBFS dry RMS and −24.209728 dB above 2 kHz. The relative high band rises
10.10 dB from STR-06. The full copy adds 14.035 dB and the 57–62 s A/B
is matched to −13.152 dBFS RMS. The 88-note stress run took 2.93 times
audio duration without Room Key and 3.15 with it for a single module.
With four modules those ratios reached 12.75 and 14.59. No allocations
occurred in the test. The additional hammer contact work is concentrated
at note onset. Full-keyboard chords remain too costly for real time.
