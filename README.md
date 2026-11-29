# GRM Monolith

VST3 and Standalone modular physical modeling synthesizer built on [cppgrm](https://github.com/innermost47/cppgrm) and [JUCE](https://juce.com).

Driven by relational physics and modal synthesis: **GRM Monolith solves coupled vibrating bodies in real time, arranges synthesis parameters into a multi-column rack, includes an interactive 88-key piano keyboard, and runs the audio engine safely on a dedicated real-time thread.**

Free software under the AGPL-3.0.

![GRM Monolith UI](docs/screenshot.png)

## Video demo

[![Watch the GRM Monolith Kick Drum demo on YouTube](https://img.youtube.com/vi/pRZXzl0ZM4A/maxresdefault.jpg)](https://www.youtube.com/watch?v=pRZXzl0ZM4A)  

[![Watch the GRM Monolith demo on YouTube](https://img.youtube.com/vi/HEzpGXRavG8/maxresdefault.jpg)](https://www.youtube.com/watch?v=HEzpGXRavG8)  

## The GRM Family

* **[grm-core](https://github.com/innermost47/grm-core)**: the Global Relational Model and the research behind it.
* **[cppgrm](https://github.com/innermost47/cppgrm)**: the relational solver engine, one single C++17 header with no dependencies.
* **[pygrm](https://pypi.org/project/pygrm/)**: the same engine as a Python package for prototyping physical networks.
* **[GRM Guitar](https://github.com/innermost47/grm-guitar-vst)**: a physically modeled guitar using a split-thread real-time architecture.
* **[GRM Hand Pan](https://github.com/innermost47/grm-hand-pan)**: a physically solved handpan (D Kurd) with its own touch sequencer.

---

## Features

* **4-Module Acoustic Assembly**: Couple up to four independent physical vibrating bodies (*Strings, Bars, Membranes, Thin Discs, Plates, Acoustic Tubes*) through an impedance transfer network.
* **3D Shape Profiling (`shape_z`)**: Continuous morphological transformation—morph a flat plate into a dome, bowl, or bell (shallow spherical shell behavior), flare a cylindrical tube into a cone or horn, or curve a bar into an arch.
* **Multi-Column Modular Rack UI**: Organizes synthesis controls into 6 dedicated columns (`EXCITER`, `MODULE 1` to `MODULE 4`, and `COUPLING & ROOM`).
* **Full-Width 88-Key Piano**: Built-in responsive MIDI keyboard spanning A0 to C8, playable with mouse input or external MIDI controllers.
* **Room & Space Acoustics (`RoomDSP.hpp`)**: Sabine 4-line Feedback Delay Network (FDN) reverberation stage for placing coupled physical models into virtual acoustic spaces.

---

## 4-Body Modular Physical Synthesizer

The synthesizer models a coupled acoustic system where excitation and inter-body transfer shape timbre and resonance physically rather than via samples:

```text
       EXCITER (Strike / Pluck / Bow)
                      │
                      ▼
               ┌──────────────┐
               │   MODULE 1   │ (e.g. 1D String, 2D Skin, etc.)
               └──────┬───────┘
                      │
                      ▼  ◄── Coupling 1->2 (Bridge / Contact transfer)
               ┌──────────────┐
               │   MODULE 2   │ (e.g. 2D Soundboard, Drum Shell...)
               └──────┬───────┘
                      │
                      ▼  ◄── Coupling 2->3 & Direct 1->3
               ┌──────────────┐
               │   MODULE 3   │ (e.g. Acoustic Tube / Cavity)
               └──────┬───────┘
                      │
                      ▼  ◄── Coupling 3->4
               ┌──────────────┐
               │   MODULE 4   │ (e.g. Resonating Cymbal / Bell)
               └──────┬───────┘
                      │
                      ▼
            SABINE ROOM & MASTER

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

The engine uses a split-thread design so relational solving and modal matrix updates never block or allocate on the real-time audio thread:

```text
  Parameter / MIDI Changes
                │
                ▼
   ┌─── Message Thread (JUCE UI) ────────────────────────────────────────┐
   │  APVTS / Multi-Column Rack Editor + Full-Width 88-Key Piano         │
   └──────────────────────────────────┬───────────────────────────────────┘
                                      │ atomics / dirty flag
                                      ▼
   ┌─── Background Worker Thread (SolverThread) ──────────────────────────┐
   │  Calls solve_network(Settings, sampleRate, Model)                     │
   │  Solves cppgrm relational physics and computes modal matrices        │
   └──────────────────────────────────┬───────────────────────────────────┘
                                      │ Mailbox::post (lock-free)
                                      ▼
   ┌─── Real-Time Audio Thread (processBlock) ────────────────────────────┐
   │  Mailbox::take (lock-free pointer swap, zero allocation)            │
   │  Engine::updateModel(Model)                                          │
   │  Engine::noteOn / noteOff / render (4 coupled modal resonator banks) │
   └──────────────────────────────────────────────────────────────────────┘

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

This project is licensed under the **GNU Affero General Public License v3.0** (AGPL-3.0-or-later), matching the licensing of [cppgrm](https://github.com/innermost47/cppgrm) and [GRM Guitar](https://github.com/innermost47/grm-guitar-vst). See [LICENSE](https://www.google.com/search?q=LICENSE) for details.

JUCE is subject to its own licensing terms (GPLv3 or commercial license from Raw Material Software).