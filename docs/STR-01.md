# STR-01 — Piano reference and baseline

## Evidence ledger

| Evidence | Provenance and scope | Use |
| --- | --- | --- |
| Observed partial frequencies in Hz | [Fletcher, Blackham & Stratton, Quality of Piano Tones, Tables I and II](https://physics.byu.edu/download/publication/1504), column obs, orders in PianoReference.hpp | Two bass tones. The tables give ideal bases 27.5 and 48.6 Hz and dimensionless B estimates. No per-observation standard errors supplied. |
| Scale and construction | [Engelbrecht, Mägi & Stulov, sections 2–3](https://homes.ioc.ee/stulov/Engart.pdf) | Estonia Parlour keys 1–10 single, 11–25 double, 26–88 triple. Design example only. Never assign this construction to the measured tones. |
| Energy exchange | [Weinreich, KTH, Two or more strings](https://www.speech.kth.se/music/5_lectures/weinreic/strings.html) | Coupled decay hypothesis for STR-05/06. No unison offsets inferred here. |
| Contact and radiation | [Chabassier et al., JASA](https://pubmed.ncbi.nlm.nih.gov/23862839/), [model equations](https://www.numdam.org/item/M2AN_2014__48_5_1241_0/), [Bork, IOA](https://www.ioa.org.uk/system/files/proceedings/ingolf_bork_grand_piano_and_upright_piano_differences_in_sound_and_radiation.pdf) | Future hypotheses for hammer, bridge, soundboard and radiation. No fitted material constants. |
| Candidate independent recordings | [MAPS](https://zenodo.org/records/18160555) | Use identified acoustic Disklavier sessions only, separate takes and microphone conditions. No MAPS data included or evaluated. |

## Identification protocol

The GRM solves one positive B per tone using the paper's convention
`f(n) = n f_ideal sqrt(1 + B n²)`. The ideal frequency is the table heading,
not the observed first partial. Orders 10, 16, 20 and 28 constrain B.
Orders 6, 14, 24 and 32 are withheld. Equal weights on log frequency errors
are a benchmark convention, not a measured uncertainty. Published B is a
cross-check only. Held-out orders test the law within each tone, not
generalisation to new instruments. The steel string model uses a normalised
first partial. Compare at the corresponding MIDI key and retain any tuning
difference in the reported errors. No physical length, winding or tension can
be uniquely recovered from these observations alone.

## Local musical inputs

Two optional files supplied by Anthony, identified by SHA-256. No MIDI or recording is distributed.

| Piece | SHA-256 | Attacks | MIDI range | Velocities | CC64 |
| --- | --- | ---: | --- | --- | ---: |
| Comptine d'un autre été | D814291107A59DE74B2C89D1675E42E378E8CB6E6AF49950043A31541DCDC4FC | 1210 | 50–93 | 64, 80 | 0 |
| La Valse d'Amélie | 4D1935F3B3549AE8BAF8804A45E768CBB27E630C27AEBA4A0101348E2A6EC11F | 1147 | 36–88 | 80 | 0 |

The [listening reference](https://www.youtube.com/watch?v=mwMHigzTmkw) has no verified audio here.
A compressed performance with unknown piano, room and microphone cannot
supply isolated material measurements. Compare phrasing and spectral evolution
only after time alignment and loudness matching. Keep this separate from identification.

## Reproduction

Baseline source tree 2beb239, cppgrm 385ae0d, Windows x64 Release.
Run from the repository root in PowerShell with the project dependencies available.

```powershell
cmake --build build --config Release --target GrmMonolithTests
$test = 'build/tests/GrmMonolithTests_artefacts/Release/GrmMonolithTests.exe'
& $test --only PianoBenchmark --piano-full > build/piano.log
if ($LASTEXITCODE) { throw 'Benchmark failed' }
$rows = Get-Content build/piano.log | Where-Object { $_ -match '^key,' }
if ($rows.Count -ne 528) { throw 'Incomplete sweep' }
Compare-Object (Get-Content docs/str-01-baseline.csv | Select-Object -Skip 1) $rows
Get-ChildItem "$HOME/Downloads/Tiersen*.mid" | ForEach-Object {
    & $test --only PianoBenchmark --piano-midi $_.FullName
    if ($LASTEXITCODE) { throw 'MIDI benchmark failed' }
}
```

The default test covers MIDI 21, 60 and 108. The full sweep covers all
88 keys at velocities 32, 80 and 120, each with pedal up and down.
These are repeatable test choices. The controls come from
[ParameterRegistry](../src/core/modules/ParameterRegistry.cpp) with module 2 disabled.
Module 1 is the default steel String with Strike, key tracking on, Beating off.
Its knob values describe a software baseline, not a measured piano scale.
NetworkSolver and NoteMapSolver resolve the model before playback.
The benchmark never injects the fitted B values into the engine.

Each take starts with Engine reset at 48 kHz, 256 frames per block.
The dry stereo stem includes its output stage and excludes Room.
Release occurs at 256 ms. When selected, CC64 stays down through the tail.
The 64 ms windows are [0,64), [192,256) and [448,512) ms.
Energy is 10 log10 of the sum of squared stereo samples with the
[BandEnergy](../tests/support/measure/BandEnergy.cpp) floor, not SPL or peak dBFS.
The high band column subtracts total attack energy from energy through
the existing cascaded 2 kHz high-pass in dB. All metrics are observations,
not additional fitted physics. Compare-Object checks exact printed rows
on the same build. Inspect small floating-point differences on other platforms.

The MIDI reader merges tracks after tempo conversion, sends note events
and CC64 to one instrument at the nearest sample, and includes 256 ms
after the last supported event. It does not interpret program changes,
per-channel instruments or other controllers. The piece row reports attack
count, last event time in seconds, stereo RMS dBFS and high-band ratio in dB.
This is a playback regression probe. It does not quantify similarity to a recording.

## Listening copy for each STR ticket

Use the same La Valse d'Amélie MIDI identified above. Set the ticket name to
the current stage and keep previous copies for listening comparisons.

```powershell
$stage = 'STR-01'
$midi = (Get-ChildItem "$HOME/Downloads/Tiersen*Valse*.mid").FullName
if ((Get-FileHash -LiteralPath $midi).Hash -ne '4D1935F3B3549AE8BAF8804A45E768CBB27E630C27AEBA4A0101348E2A6EC11F') {
    throw 'Unexpected MIDI'
}
New-Item -ItemType Directory -Force -Path examples/listening | Out-Null
& $test --only PianoBenchmark --piano-midi $midi --piano-wav "examples/listening/$stage-La-Valse-Amelie.wav"
if ($LASTEXITCODE) { throw 'Listening export failed' }
```

The export uses the exact dry samples measured above. One constant gain
sets the sample peak to −1 dBFS across both channels for listening.
This does not match perceived loudness. Report the gain with each take
and compare unscaled RMS for level changes. The writer checks the frame
count and format (48 kHz stereo PCM, 24 bits) and refuses an existing path.
Keep listening copies local, outside version control.

## Results

The partial rows give MIDI key, order, observed Hz, GRM prediction Hz and
raw StringTopology frequency Hz. These are modal comparisons before damping
and radiation, not peaks estimated from the rendered audio.

| MIDI | Solved B | Published B | Mean absolute cents, GRM | Ideal harmonic | Current String |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 21 | 0.000525579389 | 0.00053 | 5.1595 | 172.5826 | 20.8682 |
| 31 | 0.000272665260 | 0.00028 | 4.6814 | 95.5394 | 244.9541 |

The test checks convergence, the fitted B snapshots within 1e-8 absolute
numerical tolerance, and lower held-out mean absolute error than the harmonic
model. It checks finite non-silent audio, increasing attack energy with velocity
and a stronger sustained tail on key 60. The snapshots are regression data,
not priors or confidence bounds.

At velocity 80 the [full baseline](str-01-baseline.csv) shows a 77.14 dB
attack energy difference from MIDI 21 to 108 and a 14.13 dB drop from 105
to 106. Investigate strike spectrum, mode selection and gain separately.
This test alone cannot attribute the differences to any one mechanism.

| MIDI playback | Attacks | Last event (s) | RMS (dBFS) | High band (dB) |
| --- | ---: | ---: | ---: | ---: |
| Comptine d'un autre été | 1210 | 132.000000 | -39.992286 | -41.992143 |
| La Valse d'Amélie | 1147 | 138.515645 | -41.240206 | -41.574391 |

These are measurements of the default engine playing the local MIDI files.
No acoustic recording has been matched. A future paired dataset should keep
separate instrument and take identifiers, note and pedal timings, dynamics,
microphone geometry and calibration. Reserve entire takes before fitting.
Measure partial tracks, beating periods, early and late decay, attack spectrum
and release envelopes only where isolated events and the noise floor permit.
Flag unobservable quantities instead of substituting synthetic measurements.
