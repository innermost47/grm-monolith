# GRM Monolith 0.3.0: a real snare, and Mac and Linux

GRM Monolith now runs on Windows, macOS (VST3 and AU, Intel and Apple silicon) and Linux. The snare wires
become a small instrument of their own under every membrane, with a head, air and strands, and the interface
is reorganised.

![GRM Monolith 0.3.0](https://github.com/innermost47/grm-monolith/raw/v0.3.0/docs/screenshot-0.3.0.png)

## Sound

- **A snare unit under every membrane**: the snare-side head of a real 14 in drum (3 mil Mylar), pushed by
  the air in the shell, with its steel strands lying on it. The body you play pushes the air, the air pushes
  the head, and the strands rattle on it. The strands no longer load the body itself, so the pitch stays put,
  and the rattle no longer changes with the body's tension, density or listening point.
- **Five settings of its own**, in a SNARES section:
  - **Snares**: the strainer, from off to tight;
  - **Head**: the tension of the snare-side head;
  - **Coupling**: how much of the shell's air joins the body to the head;
  - **Strands**: 8 to 42, as sold;
  - **Level**: the unit's share of the module's output.
- **More air, more rattle**: a large head moves more air than a small one, as on a real drum. A small,
  keytracked membrane barely moves the snares: for a snare drum, turn Keytrack off and give the head a real
  size.
- **No clicks**: turning the strainer while the drum rings, or switching it on and off, is smooth.

## Sequencer

- **Solo** on every track, next to the mute: while any track is soloed, only the soloed tracks play. Solos are
  saved with the project.
- Play/stop, random and clear are icons now, on each track too.

## Interface

- **Sympathy** has its own panel above Room Acoustics, with all six pairs of modules named in full
  (Alpha · Beta…).
- The **mixer** moves to the bottom right, and its pan knobs show an LFO's swing like every other knob.
- The name sits at the top left; the preset bar, panels and sequencer share one frame; Save is an icon.

## Platforms

- **Windows, macOS and Linux** builds, published automatically for every release: VST3 and Standalone
  everywhere, plus AU on macOS (one universal build for Intel and Apple silicon).

## Good to know

- Snares are for membranes only now: a plate or a bell with snares from 0.2.0 opens without them.
- A 0.2.0 membrane with snares opens with the new unit at the same strainer setting; it sounds different (the
  rattle comes from the snare-side head).
- macOS builds are not notarised: the first time, right-click the plugin or the app and choose Open, or allow
  it in System Settings > Privacy & Security.
