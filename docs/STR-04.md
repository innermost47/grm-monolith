# STR-04 — Adaptive transverse modes

## Physical scope

The [STR-03](STR-03.md) GRM wire provides tension, bending, mass, losses
and stretched tuning. Evaluate its increasing dispersion relation until the
first partial at or above the engine guard of 0.45 times sample rate. The
384-slot bound fits 88 neutral keys through 96 kHz. Lower pitches outside
the scale, doublets, modulation and higher rates may reach the cap. The
generic bank remains limited to 32. Extra modes fade in with Piano. At
full scale the high-pass estimate of missing modes is removed when the
whole band fits.

For a force sample represented by impulse F dt, the displacement recurrence
uses dt² exp(−σ dt) sinc(ωd dt) / mass, with sinc(x) = sin(x)/x. This follows
by sampling the [damped oscillator impulse response](https://www.ladisk.si/data/pdf/AdvDyn_Impact_excitation.pdf#page=10).
Velocity is still a first difference. No equalizer or new material constant
is involved.

[Weinreich](https://www.nat.vu.nl/~henkb/Betamusica/Weinreich.pdf#page=3)
describes the separate transverse polarizations and the role of the bridge.
The GRM constrains equal frequencies for a round wire with fixed supports.
Independent transverse histories share those poles. The current hammer
excites only the vertical plane. The horizontal port is tested with a
separate impulse and is silent in the musical render until a lateral force
is identified. No empirical mixing ratio or double decay was inferred.

Following [Bank and Sujbert, DAFx 2004, sections 2 and 5](https://home.mit.bme.hu/~bank/publist/dafx04.pdf),
the uniform fixed-end axial estimate satisfies 4 L² μ f² = E A. The
load-bearing area A is approximated by the steel core and μ includes the
winding. GRM predicts 407.04 Hz at A0 and 71 keys with an axial fundamental
below 21.6 kHz. These estimates have no measured uncertainty. Longitudinal
radiation is excluded pending nonlinear drive, losses and transfer data.

## Verification

PianoBenchmark sums the continuous impulse response independently for
both transverse planes on all keys, with a one-sample offset. Relative
L2 error over 32 frames is below 1e-6 at 44.1, 48 and 96 kHz. Maximum
counts are 247, 258 and 370. This checks convergence within the chosen
band and the prescribed force model. It does not establish acoustic fit.
All [528 observations](str-04-baseline.csv) are finite. Attack energy
range at velocity 80 increases from 43.98 to 44.89 dB.

On the local Release build, 88 sustained notes take 0.861 times audio
duration for one module and 3.985 for four. With Room Key the corresponding
ratios are 1.704 and 7.244. These are short stress runs. Zero allocations
were observed during playback. A voice slot occupies 390080 bytes.
Real-time playback under these extreme loads remains unresolved.

La Valse d'Amélie uses the STR-03 protocol and 1,147 attacks. Dry RMS
is −50.476707 dBFS, above-2-kHz ratio −31.245334 dB, listening gain
+33.569 dB. The 57–62 s A/B has matched RMS of −12.199 dBFS.
