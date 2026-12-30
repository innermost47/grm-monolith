# STR-10 — Inverse string identification and transfer

## What the peaks can identify

[StringIdentification](../src/core/strings/StringIdentification.cpp) accepts numbered partials,
in Hz, with positive absolute standard errors. It fits two positive unknowns in a
cppgrm network, the ideal fundamental and the dimensionless dispersion B in
`f(n) = n f_ideal sqrt(1 + B n²)`. A slope in squared reduced frequency supplies
the initial point only. Each GRM residual is in Hz and weighted by the given error.
Coincident orders or a nonpositive slope or intercept cannot initialize a physical
fit. The node uncertainties are local linear approximations. The product of core
stiffness and geometry cannot be separated from string tension by this spectrum
alone. No fictitious length, material or winding has been assigned.

The solver runs outside audio. The independent instrument comparisons below
are diagnostics. There is no automatic replacement of the physical Parlour scale.

## Withheld partials

[Fletcher, Blackham and Stratton, Tables I and II](https://physics.byu.edu/download/publication/1504)
supply the same peak readings and split as [STR-01](STR-01.md). This time the base
frequency is unknown too. We assume uniform rounding to the nearest Hz, sigma
1/sqrt(12) Hz. The paper does not supply independent measurement uncertainties.

| MIDI | Ideal Hz ± local sigma | B ± local sigma | Sum of squared standardized residuals | Withheld MAE (cents) | Harmonic baseline (cents) |
| --- | --- | --- | ---: | ---: | ---: |
| 21 | 27.3430 ± 0.0194 | 0.00055472 ± 0.00000316 | 6.53 | 3.09 | 172.58 |
| 31 | 48.2046 ± 0.0188 | 0.00030877 ± 0.00000154 | 204.51 | 7.52 | 95.54 |

There are two residual degrees of freedom in each fit. Especially on MIDI 31,
rounding alone fails to account for the mismatch. The small formal sigmas
cannot support confidence claims about the piano. A second test doubles the
input errors and checks the corresponding change in the GRM uncertainties.
Re-identifying all 88 Parlour strings from their first two partials is an
algebraic round trip, separate from the external checks.

## Independent comparison across the keyboard

[Tian Cheng, PhD thesis, pp. 75–76, Eq. 4.1 and Fig. 4.1(b)](https://www.eecs.qmul.ac.uk/~simond/phd/TianCheng-PhD-Thesis.pdf#page=76)
reports the RWC piano's estimated dispersion from spectral analysis.
Source PDF SHA-256 `5786c95af43d8b0f9f81ed9bbb7674377df57da1e67acc455c531f32fa13b81b`.
Reproduce the reading with `pdftocairo -f 76 -l 76 -svg`. In the lower graph's
local coordinates the right and left endpoints are 5062.5 and 1042.5. Round
21 + 87 (x − 1042.5) / 4020 to the nearest MIDI number. The largest horizontal
deviation is 0.161 key. Decade ticks at 2512.5, 3090 and 3667.5 correspond to
−4, −3 and −2 in log10 B. The vector grid step is 7.5 units. Store the integer
ordinates relative to 2512.5 in [ChengReference.hpp](../tests/support/reference/ChengReference.hpp).

81 vertices survive in the plotted line. MIDI 41, 42, 43, 48, 50, 69 and 100 lie
on line segments. For these the GRM constrains second differences of log10 B
to zero. A uniform rounding model gives 1 / (77 sqrt(12)) dex per observed vertex.
The seven inferred values are reported and excluded from both fitting and scoring.
This resolution omits microphone, peak extraction, model and axis errors.
Adjacent keys may have correlated errors. The figure contains estimates,
not raw partials.

For each Parlour string count fit one multiplicative correction to B in log
space using even zero-based key indices with a vertex. Score odd indices only.
The grouping follows the Parlour geometry. The RWC winding boundaries are unknown.
Residuals are log10(model/reference). Octave error compares second-to-first
partial ratios. See the [per-key results](str-10-transfer.csv).

| Strings | Fit / withheld | Factor | Conditional sigma (dex) | Withheld bias (dex) | RMS before / after (dex) |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | 5 / 5 | 1.8388 | 0.00168 | −0.2463 | 0.2765 / 0.1269 |
| 2 | 6 / 6 | 1.2975 | 0.00153 | −0.1095 | 0.1112 / 0.0199 |
| 3 | 30 / 29 | 1.0106 | 0.00068 | +0.0064 | 0.0580 / 0.0586 |

The main mismatch is in the wound bass. A transfer factor reduces held-out
errors there but slightly worsens the plain strings. This cannot identify
whether winding stiffness, end conditions or simply another scale explains
the difference. Same-instrument measurements are needed before retuning.

## Playback checks

The [528 cases](str-10-baseline.csv) and the 24-bit listening WAV of La Valse
match STR-09 byte for byte. The two MIDI files identified in STR-01 exercise
different pieces. They provide no reference microphone signal.

| Piece | Attacks | Last event (s) | RMS (dBFS) | High-band ratio (dB) | Listening gain (dB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| La Valse d'Amélie | 1147 | 138.515645 | −29.496456 | −23.190470 | +13.425 |
| Comptine d'un autre été | 1210 | 132.000000 | −30.062108 | −22.688166 | +13.082 |

Run `GrmMonolithTests --only PianoIdentification,PianoBenchmark --piano-full`
for both the inversion report and the sweep. Lines beginning with `rwc,`
are the per-key transfer table. Supply `--piano-midi` and `--piano-wav`
as in STR-01 for a piece.

The optional [VST3 host check](../tests/host/play_vst3.py) takes the built plugin
path. It uses Pedalboard 0.9.26, Mido 1.3.3 and NumPy. Both channels played the
default patch after MIDI note-on at 44.1, 48 and 96 kHz with buffer lengths 128,
256 and 512 respectively. It checks silence before the first note and finite
stereo peak levels. This is an offline check of the binary and the main bus.

The full validation also exposed a regression in the STR-06 loss partition.
An intentionally corrupted negative loss could reach the nonnegative clamp
and leave the invalid body ringing. The bank now rejects non-finite or negative
loss before computing the partition. SafetyNet exercises corruption during
playback, clearing the bridge port and recovering on a fresh strike. The
healthy tail peak was 0.049 with or without the invalid module. The invalid
module's own peak over the same tail fell from 0.081 to zero.
