# GRM Monolith

VST3 and Standalone modular physical modeling synthesizer built on [cppgrm](https://github.com/innermost47/cppgrm) and [JUCE](https://juce.com).

Driven by relational physics and modal synthesis: **GRM Monolith solves coupled vibrating bodies in real time, features independent per-module LFO modulators with real-time animated visual rings, a live 16-step poly-acoustic modular sequencer with 5 exciter types per track, an integrated 5-channel mixer console with true stereo VU-meters and GRM auto-gain staging, universal MIDI Learn across all parameters, a streamlined multi-card modular UI, and runs the audio engine safely on a dedicated real-time thread.**

Free software under the AGPL-3.0.

![GRM Monolith UI](docs/screenshot5.png)

## Videos demos (headphones recommended for low frequencies)

https://github.com/user-attachments/assets/8ab353e1-26dd-4b88-b067-2cb9c74c6cab

https://github.com/user-attachments/assets/64c8c598-e7ec-4ce7-a754-1fc55ff63f31

https://github.com/user-attachments/assets/61572cf1-47b5-4b03-bde9-a2a0af752970

https://github.com/user-attachments/assets/c42e2256-9a13-40dc-ad24-62b1b0a5fbe6

## The GRM Family

* **[grm-core](https://github.com/innermost47/grm-core)**: the Global Relational Model and the research behind it.
* **[cppgrm](https://github.com/innermost47/cppgrm)**: the relational solver engine, one single C++17 header with no dependencies.
* **[pygrm](https://pypi.org/project/pygrm/)**: the same engine as a Python package for prototyping physical networks.
* **[GRM Guitar](https://github.com/innermost47/grm-guitar-vst)**: a physically modeled guitar using a split-thread real-time architecture.
* **[GRM Hand Pan](https://github.com/innermost47/grm-hand-pan)**: a physically solved handpan (D Kurd) with its own touch sequencer.

---

## Features

* **4-Module Acoustic Assembly**: Couple up to four independent physical vibrating bodies (*Strings, Bars, Membranes, Thin Discs, Plates, Acoustic Tubes*) through an impedance transfer matrix.
* **Independent Per-Module LFO Modulators**:
  * **Stacked Modular Sub-Cards**: Each sound module (`ALPHA`, `BETA`, `GAMMA`, `DELTA`) features its own dedicated LFO card stacked neatly beneath it.
  * **Waveforms**: Sine, Triangle, Saw, Square, and organic Chaos noise.
  * **Physical Targets**: Modulate structural properties in real time (*Tension, Loss, Shape Z, Pickup*).
  * **Visual Feedback**: Glowing modulation rings track LFO motion around target parameter knobs using matching accent colors.
* **Poly-Acoustic 16-Step Modular Sequencer**:
  * **4 Independent Tracks (`ALPHA` to `DELTA`)**: Arranged in an ergonomic 2×2 grid above the rack.
  * **Per-Step Gate, Note & Velocity**:
    * **Interactive Gate**: Click to toggle step on/off.
    * **Pitch Dropdown Menu**: Click any note box to open an instant pop-up menu featuring direct 1-click access to the current octave's 12 chromatic notes, plus submenus spanning Octaves 1 to 6.
    * **Dynamic Velocity Bar**: Interactive vertical fader per step to adjust impact and timbre dynamics.
  * **User-Selected Exciters per Track (5 Types)**: Choose independently between **Strike** (percussive hammer), **Pluck** (sharp plectrum release), **Bow** (continuous friction stroke), **Blow** (air jet turbulence), or **Break** (structural fracture/snap).
  * **Simultaneous Inter-Body Coupling**: Firing individual exciters on different modules does *not* disable coupling; vibrating bodies continue to exchange energy, creating complex sympathetic resonances and organic acoustic textures.
  * **Live Transport & Interactive BPM**:
    * Seamless switching between **DAW Sync** (sample-accurate host PPQ alignment) and **Free BPM** (autonomous internal clock, fully responding to host Play/Stop transport).
    * Smooth tempo editing via dedicated `[-]` / `[+]` stepping buttons with hold-to-repeat auto-acceleration, continuous vertical click-and-drag, or mouse wheel scrolling (20 to 300 BPM).
    * Musical **Randomize** (generates riffs locked to pentatonic/minor scales) and **Clear** controls per track and globally.
    * Real-time luminous playhead tracker.
* **Integrated 5-Channel Mixer Console**:
  * **Dedicated Channel Strips**: Individual vertical faders with tick marks, stereo panning knobs (`Pan`), and independent channel labeling for `ALP`, `BET`, `GAMMA`, `DEL`, and `MST`.
  * **True Stereo VU-Meters**: Real-time peak level monitoring that accurately reflects stereo panned positioning across left and right channels.
  * **GRM Relational Auto-Gain Staging**: Automatically balances output gain staging across active modules to prevent volume spikes when layering physical bodies.
* **Smart Parameter State Management**:
  * Dynamic GUI state listener that automatically disables, grays out, and locks irrelevant or inactive controls (e.g., disabling all parameters when a module is set to **"Off"**, or graying out **Tension** on rigid beams/plates that rely purely on bending stiffness).
* **Universal MIDI Learn**:
  * **Contextual Right-Click**: Right-click any knob, toggle button, or combo box to open a context menu (`MIDI Learn`, `Unmap CC`, `Clear All`).
  * **Zero-Overhead Audio Processing**: 100% lock-free, zero-allocation MIDI CC processing on the real-time audio thread.
  * **Visual Feedback**: Real-time pulsing amber indicator (`[ LEARN CC... ]`) while waiting for controller input, followed by a bright cyan badge (`[CC xx]`) once assigned.
  * **Session Persistence**: Full automatic XML serialization and restoration of MIDI CC mappings inside your DAW project or preset state.
* **Real-Time Parameter Tweaking**:
  * Continuous coefficient updates without resetting modal states (`keepState = true`), allowing knobs (*loss, tension, thickness, density, Young's modulus, geometry, shape_z, shape_x, shape_y*) to be swept live while sequences loop without clicks or voice drops.
* **Advanced 3D Shape Profiling (`shape_z`, `shape_x`, `shape_y`)**: Continuous morphological transformation—warp plate geometry into domes or elliptical profiles, flare acoustic tubes, or curve structural beams along multiple axes.
* **Multi-Card Modular Rack UI**: Organizes synthesis controls into distinct modular cards (`ALPHA`, `BETA`, `GAMMA`, `DELTA`, `COUPLING & ROOM`, and the `MIXER`) with uniform grid spacing and clean minimal rotary knobs.
* **Room & Space Acoustics (`core/RoomDSP`)**: Sabine 4-line Feedback Delay Network (FDN) reverberation stage with fractional delay smoothing and soft-saturation feedback protection.

---

## 4-Body Modular Physical Synthesizer

The synthesizer models a coupled acoustic system where excitation and inter-body transfer shape timbre and resonance physically rather than via samples.

In sequencer mode, each module can receive its own independent excitation while acoustic coupling remains fully active:

```text
  SEQUENCER TRACK 1           SEQUENCER TRACK 2           SEQUENCER TRACK 3           SEQUENCER TRACK 4
(Strike/Pluck/Bow/Blow/Break)(Strike/Pluck/Bow/Blow/Break)(Strike/Pluck/Bow/Blow/Break)(Strike/Pluck/Bow/Blow/Break)
          │                           │                           │                           │
          ▼                           ▼                           ▼                           ▼
   ┌──────────────┐            ┌──────────────┐            ┌──────────────┐            ┌──────────────┐
   │    ALPHA     │──Coupling─►│     BETA     │──Coupling─►│    GAMMA     │──Coupling─►│    DELTA     │
   │ (e.g. String)│    1->2    │  (e.g. Bar)  │ 2->3 & 1->3│  (e.g. Disc) │    3->4    │ (e.g. Plate) │
   └──────┬───────┘            └──────┬───────┘            └──────┬───────┘            └──────┬───────┘
          │                           │                           │                           │
          └───────────────────────────┴─────────────┬─────────────┴───────────────────────────┘
                                                    │ Out Mix & Auto-Gain
                                                    ▼
                                           MIXER, ROOM & MASTER
```

### Supported Topologies per Module

1. **1D String**: Clamped inharmonic string with stiffness.
2. **1D Bar**: Free-free Euler-Bernoulli beam (marimba, xylophone, chime).
3. **2D Membrane**: Circular tensioned membrane (drum skins, toms, kicks).
4. **2D Disc**: Free-edge circular plate with Chladni modes (cymbals, gongs, handpans, bells).
5. **2D Plate**: Rectangular Kirchhoff plate (metal plates, soundboards).
6. **Acoustic Tube**: Longitudinal fluid column with viscothermal and radiation losses.

---

## Architecture

The engine uses a split-thread design combined with an atomic lock-free communication pipeline:

```text
  Incoming MIDI (Notes / CC) & DAW Transport (PPQ / BPM)
                           │
                           ▼
   ┌─── Real-Time Audio Thread (processBlock) ───────────────────────────┐
   │  • MidiLearnManager: lock-free CC dispatcher & parameter controller │
   │  • SequencerEngine: sample-accurate 16-step clock (Sync / Free)     │
   │  • Mailbox::take: lock-free pointer swap, zero allocation           │
   │  • Engine::updateModel: live modal coefficient update (keepState)   │
   │  • Engine::triggerSequencerModule: per-track excitation & note pitch │
   │  • 4 coupled modal resonator banks with inter-body transfer         │
   │  • 5-Channel Mixer Console + True Stereo VU-Meters + GRM Auto-Gain  │
   │  • Sabine FDN RoomDSP + Master Transparent Brickwall Limiter        │
   └──────────────────────────────────▲──────────────────────────────────┘
                                      │ Mailbox::post (lock-free)
   ┌─── Background Worker Thread (SolverThread) ─────────────────────────┐
   │  • Solves cppgrm relational equations on parameter changes          │
   │  • Computes physical tension, mass, and modal frequencies           │
   └──────────────────────────────────▲──────────────────────────────────┘
                                      │ atomic dirty flag
   ┌─── Message Thread (JUCE UI) ────────────────────────────────────────┐
   │  • Multi-Card Modular Rack Editor (Alpha-Delta, LFOs, Mixer, Room)  │
   │  • StepSequencerComponent: 2x2 grid, note dropdowns, velocity bars  │
   │  • MIDI Learn popup menu handler & visual CC feedback               │
   └─────────────────────────────────────────────────────────────────────┘
```

---

## Build Instructions

### Prerequisites

* **CMake 3.22+**
* **Git**
* A **C++17** compatible compiler:
  * Windows: **Visual Studio 2022** (Desktop development with C++) or MSVC Build Tools + Ninja
  * macOS: **Xcode 13+** / Clang
  * Linux: **GCC 9+** or **Clang 10+** (with ALSA, X11, and FreeType packages)

CMake automatically fetches [cppgrm](https://github.com/innermost47/cppgrm) and [JUCE](https://juce.com).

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

* **VST3**: `build/GrmOpenLabs_artefacts/Release/VST3/GRM Monolith.vst3`
* **Standalone**: `build/GrmOpenLabs_artefacts/Release/Standalone/GRM Monolith.exe`

---

## License

This project is licensed under the **GNU Affero General Public License v3.0** (AGPL-3.0-or-later), matching the licensing of [cppgrm](https://github.com/innermost47/cppgrm) and [GRM Guitar](https://github.com/innermost47/grm-guitar-vst). See [LICENSE](LICENSE) for details.

JUCE is subject to its own licensing terms (GPLv3 or commercial license from Raw Material Software).