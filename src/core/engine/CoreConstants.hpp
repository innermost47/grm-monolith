// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <limits>

namespace instrument
{
	// ---- Mathematics ---------------------------------------------------------------
	constexpr double PI = 3.14159265358979323846;
	// Bessel functions (core/bodies/Bessel.h): trapezoidal points of Bessel's integral, exact to double precision up to
	// order 10 and argument 15 (the membrane's modes).
	constexpr int BESSEL_QUADRATURE_POINTS = 32;
	constexpr double SQRT2 = 1.41421356237309504880;

	// ---- Engine layout -------------------------------------------------------------
	constexpr int NUM_MODULES = 4;
	constexpr int EDIT_HISTORY_LIMIT = 128;
	inline constexpr const char *MODULE_NAMES[NUM_MODULES] = {"Alpha", "Beta", "Gamma", "Delta"};
	constexpr int MODES_PER_MODULE = 32;
	// DAFx-16, fig. 9 uses 133 partials on C3. Allow a full octave below and doublets.
	constexpr int JIVA_MODE_CAPACITY = 2 * 133;
	// A drum head up to 11 times its first mode: above, a stroke would only be the residual click of its contact.
	constexpr int DRUM_MODE_CAPACITY = 112;
	// Storage bound for the full Parlour scale through 96 kHz (see PianoBenchmark).
	constexpr int PIANO_MODE_CAPACITY = 384;
	// Including simultaneous unison members. The 96 kHz scale peaks at key 11.
	constexpr int BANK_MODE_CAPACITY = 640;
	constexpr int MAX_RAW_MODES = BANK_MODE_CAPACITY;
	// Notes that no other one ever cuts short, however heavy they are: of the hands, then of all the tracks of the sequencer together.
	constexpr int MAX_VOICES = 8, TRACK_VOICES = 16;
	constexpr int FADE_VOICES = 2; // spare slots while the voices that gave way fade
	constexpr int SPARE_VOICES = MAX_VOICES + TRACK_VOICES + FADE_VOICES; // slots kept for them
	// Beyond those, a note rings to its end as long as there is time to compute it: what the ringing notes may ask of the
	// processor together, in modes a sample. Measured (VoiceBudget): a mode takes about 0.005 % of a core, the rest of a voice as long as sixty.
	constexpr int VOICE_WORK = 5500, VOICE_OVERHEAD = 60;
	// Someone who says words asks for as much as so many modes: 15 % of a core (SaidWords). Five of them at once would leave no time for the rest.
	constexpr int SPEAKER_WORK = 3000, MAX_SPEAKERS = 4;
	constexpr double EASY_LOAD = 0.7, LEAST_VOICE_WORK = 0.25; // of the time of a block: past it, a slower machine keeps fewer ringing notes

	// ---- Sequencer -----------------------------------------------------------------
	constexpr const char *AUTO_TANPURA_ID = "tanpura_auto";
	constexpr const char *SEQ_ROUTE_ID = "sequencer";
	constexpr int SEQ_STEPS = 16; // default 4/4 bar and maximum visible page
	constexpr int SEQ_BAR_CAPACITY = 3 * SEQ_STEPS; // the longest bar
	constexpr int SEQ_MAX_BARS = 8;					// of a scene, as long as they fit
	constexpr int SEQ_CAPACITY = SEQ_MAX_BARS * SEQ_STEPS;
	constexpr int SEQ_TRACKS = 6; // one for each place that keys play (place::PLAYED)
	constexpr double SEQ_STEP_IN_QUARTERS = 0.25;
	constexpr double SEQ_STEPS_PER_QUARTER = 4.0;
	constexpr double SECONDS_PER_MINUTE = 60.0;
	// A track's phrase (models/rolls/Phrase.hpp). The length only bounds the clock's precision: a day at 180 BPM.
	constexpr double PHRASE_DEFAULT_QUARTERS = 16.0;
	constexpr double PHRASE_MIN_QUARTERS = 1.0;
	constexpr double PHRASE_MAX_QUARTERS = 262144.0;
	constexpr int PHRASE_DEFAULT_BARS = 4;
	constexpr double PHRASE_MIN_NOTE = 1.0 / 64.0; // quarter notes
	constexpr double PHRASE_WIDEST_GRID = 4.0;	   // the same
	constexpr float PHRASE_STROKE_TOLERANCE = 0.012f; // travel, for a curve drawn by hand
	// Recording: a knob is in the hand until it rests this long, and a change that comes after a pause is a jump.
	constexpr double PHRASE_TOUCH_QUARTERS = 2.0;
	constexpr double PHRASE_STEP_QUARTERS = 0.12;
	constexpr float PHRASE_CONTROLLER_STEP = 1.5f / 127.0f;
	constexpr float PHRASE_RECORD_TOLERANCE = 0.6f / 127.0f; // MIDI 1.0 steps are redrawn as slopes
	constexpr double PHRASE_BEND_OCTAVES = 3.0; // a full bend is an eighth-power curve
	constexpr int PHRASE_BEND_STEPS = 8;		// points that redraw the rest of a bent segment cut in two
	constexpr int PHRASE_SHAPE_KNOTS = 48;		// per quarter note: binary and triplet places fall on one
	constexpr float PHRASE_SHAPE_TOLERANCE = 0.008f; // one MIDI controller step
	constexpr double SCHEDULER_JUMP_TOLERANCE_SAMPLES = 1.0;
	constexpr int MAX_STEP_EVENTS_PER_BLOCK = 64;
	constexpr float SEQ_MIN_BPM = 20.0f;
	constexpr float SEQ_MAX_BPM = 300.0f;
	constexpr int SEQ_NOTE_MIN = 24;  // C0 (C3 = 60): the notes a step can hold, from the grid, the wheel or a transposition
	constexpr int SEQ_NOTE_MAX = 107; // B5
	// A step's values before any edit: off, no slide, this velocity, and each track's own note.
	constexpr float SEQ_DEFAULT_VELOCITY = 0.8f;
	constexpr int SEQ_CURVES = 3;				// curves of a track, each on a knob of its choice
	constexpr float SEQ_CURVE_DEFAULT = 1.0f; // a step's share of that knob: all of it
	constexpr float SEQ_ZONE_BEYOND = 0.55f; // of the Strike Point knob on each side, for the strokes of a drum
	constexpr float SEQ_ARTICULATION_INHERIT = -1.0f; // use the module's Strike Point / velocity-driven Hardness
	constexpr int SEQ_DEFAULT_NOTES[SEQ_TRACKS] = {48, 60, 67, 72, 52, 62};
	// Scenes: the steps of every track, one bar each, in banks A to D (as GRM Hand Pan). In the scenes' MIDI mode,
	// key SEQ_SCENE_KEY_FIRST (C1, C3 = 60) plays the first scene of bank A and the next keys the following
	// ones, bank after bank (A: C1-D#2, B: E2-G3, C: G#3-B4, D: C5-D#6).
	constexpr int SEQ_SCENE_BANKS = 4;
	constexpr int SEQ_SCENES_PER_BANK = 16;
	constexpr int SEQ_SCENES = SEQ_SCENE_BANKS * SEQ_SCENES_PER_BANK;
	constexpr int SEQ_PATTERNS = 8; // of each track, in every scene
	constexpr int SEQ_SCENE_KEY_FIRST = 36;
	// A parameter in the JUCE value tree's XML (AudioProcessorValueTreeState): <PARAM id value/>.
	constexpr const char *APVTS_PARAM_TAG = "PARAM";
	constexpr const char *PRESET_NAME_ATTRIBUTE = "preset";
	constexpr const char *PRESET_DIRTY_ATTRIBUTE = "presetDirty";
	constexpr const char *APVTS_PARAM_ID = "id";
	constexpr const char *APVTS_PARAM_VALUE = "value";

	// What the MIDI keys play: the automatable session parameter SEQ_MIDI_MODE_ID.
	constexpr const char *SEQ_MIDI_MODE_ID = "seq_midi_mode";
	constexpr int SEQ_MIDI_MODE_NOTES = 0;
	// How often the parameters follow the selected scene's sound (SceneSoundSync), on the interface's thread.
	constexpr int SCENE_SOUND_SYNC_HZ = 60;
	constexpr int SEQ_MIDI_MODE_SCENES = 1;
	constexpr int MIDI_NOTE_NUMBER_MAX = 127;

	// Slide (TB-303 style): the pitch glides exponentially, with a fixed time whatever the interval. The 303 slides
	// its pitch voltage through an RC before the exponential converter: 100 kOhm (DAC) x 220 nF (C35) = 22 ms
	// (synth-diy list, 2012), 95 % of the way in 3 tau = 66 ms; Open303 (R. Schmidt): "The TB-303 had a slide
	// time of 60 ms". Semantics (R. Whittle, firstpr.com.au/rwi/dfish/303-slide.html): a slide on a step ties it
	// to the next one, the gate stays high, no new attack.
	constexpr double SLIDE_TIME_CONSTANT_SECONDS = 0.022;
	constexpr double SLIDE_SETTLED_SEMITONES = 1e-3; // closer than this, the glide lands on its note


	// ---- Tuning --------------------------------------------------------------------
	constexpr double A4_FREQUENCY = 440.0;
	constexpr int A4_MIDI_NOTE = 69;
	constexpr int OCTAVE_SEMITONES = 12;
	constexpr double SEMITONES_PER_OCTAVE = OCTAVE_SEMITONES;
	constexpr int NOTE_NAME_OCTAVE_OFFSET = 2; // C3 = MIDI 60, as Bitwig, Ableton and Yamaha name notes

	// ---- Physics -------------------------------------------------------------------
	constexpr double SPEED_OF_SOUND = 343.0; // m/s, dry air at 20 degC
	constexpr double AIR_DENSITY = 1.204;	 // kg/m^3, dry air at 20 degC, 1 atm
	constexpr double SABINE_CONSTANT = 0.161;

	// ---- Family scaling: how instrument makers spread a change of note over a body's dimensions ----------
	// A keytracked body is solved by the GRM network for every note (NoteMapSolver): the body's law plays the note
	// exactly, the knobs set the body at its own pitch, and each dimension follows its instrument family as
	// x ~ f^exponent, held as a measurement whose sigma (dex) is spread x |log10(f / f_own)|, the spread being the
	// half-range of the published values. A free dimension gives what the law asks; a pinned one keeps its knob.
	// Piano strings: length x1.88 to x1.94 per octave down, tensions kept comparable, longer strings thicker
	// (HyperPhysics, "Piano strings"; Conklin, KTH lectures on piano design, "Strings").
	constexpr double SCALING_STRING_SIZE_EXPONENT = -0.933;
	constexpr double SCALING_STRING_SIZE_SPREAD = 0.023;
	// Timpani: a standard set of 32/29/26/23 in drums plays D2-A3, each drum a fifth by its head tension; a 33 in drum
	// reaches C2 and a 20 in piccolo C4 (Wikipedia, "Timpani"): diameter ~ f^-0.48 (set) and f^-0.36 (extremes).
	constexpr double SCALING_MEMBRANE_SIZE_EXPONENT = -0.42;
	constexpr double SCALING_MEMBRANE_SIZE_SPREAD = 0.06;
	// Marimba and xylophone bars, measured (La Favre, "Marimba bar dimensions", lafavre.us): length ~ f^-0.320 (5-octave
	// rosewood marimba), f^-0.317 (padauk marimba), f^-0.399 (Deagan xylophone); thickness ~ f^-0.040, f^-0.213 and
	// f^0. Real bars are undercut, which lowers their note: the network reconciles them with the uniform bar's law.
	constexpr double SCALING_BAR_SIZE_EXPONENT = -0.345;
	constexpr double SCALING_BAR_SIZE_SPREAD = 0.041;
	constexpr double SCALING_BAR_THICKNESS_EXPONENT = -0.084;
	constexpr double SCALING_BAR_THICKNESS_SPREAD = 0.107;
	// Bells of similar profiles: f R = k, every dimension ~ 1/f (Hibbert, "Bell weights, sizes and frequencies";
	// Rossing & Sathoff, ASA 1993).
	constexpr double SCALING_BELL_EXPONENT = -1.0;
	constexpr double SCALING_BELL_SPREAD = 0.0;
	// Organ flue pipes, Toepfer's normal scale: the diameter halves in 16 to 17 semitones (Wikipedia, "Organ flue pipe
	// scaling"; Acta Acustica 2025, aacus240117; Pykett, "Pipe scales and harmonic spectra"): bore ~ f^-0.706 to f^-0.75.
	constexpr double SCALING_TUBE_BORE_EXPONENT = -0.728;
	constexpr double SCALING_TUBE_BORE_SPREAD = 0.022;
	// Saxophones: cone half-angle 1.74 deg (soprano) and 1.52 deg (tenor, an octave lower) (Wolfe, UNSW, "Bore angle
	// of woodwinds"): the bore follows the length but for the angle, ~ f^-0.805; spread: half of its departure
	// from exact similarity (estimate, one family measured).
	constexpr double SCALING_CONE_BORE_EXPONENT = -0.805;
	constexpr double SCALING_CONE_BORE_SPREAD = 0.1;
	// Sigma (dex) of what holds exactly in a GRM network: a body's law, a knob value, a scaled dimension at the
	// body's own pitch.
	constexpr double GRM_EXACT_SIGMA_DEX = 1e-9;
	// Neutral keyboard controls shared by the parameter registry and the reference scale.
	constexpr float DEFAULT_BODY_SIZE = 0.65f;
	constexpr float DEFAULT_BODY_THICKNESS = 0.001f;
	constexpr float DEFAULT_BODY_TENSION = 80.0f;
	constexpr float DEFAULT_STRIKE_FORCE = 3.0f;
	constexpr float DEFAULT_HARDNESS = 0.5f;
	constexpr float DEFAULT_STRIKE_POSITION = 0.15f;
	constexpr float DEFAULT_BODY_LOSS = 5e-4f;

	// ---- Note map: one solved body per semitone, wide enough for every note, pitch knob and pitch LFO ------
	constexpr int MIDI_NOTE_MIN = 0;
	constexpr int MIDI_NOTE_MAX = 127;
	constexpr int MIDI_KEY_COUNT = MIDI_NOTE_MAX - MIDI_NOTE_MIN + 1;
	constexpr int VOICE_POOL_SIZE = MIDI_KEY_COUNT + FADE_VOICES;
	constexpr int AUTO_WIRES = 4;
	// The slots of the rendered voices: those of the keys (VoiceBank), the line of the sequencer, the strings of a tanpura that plays by itself.
	constexpr int LINE_SLOT = VOICE_POOL_SIZE, AUTO_SLOT = LINE_SLOT + 1;
	// Then the one where the instruments nobody plays answer the others.
	constexpr int ANSWER_SLOT = AUTO_SLOT + AUTO_WIRES, RENDER_VOICES = ANSWER_SLOT + 1;
	constexpr int NOTE_MAP_MARGIN_SEMITONES = 36; // the pitch knob and the pitch LFO together (checked below)
	constexpr int NOTE_MAP_LOWEST_NOTE = MIDI_NOTE_MIN - NOTE_MAP_MARGIN_SEMITONES;
	constexpr int NOTE_MAP_SIZE = MIDI_NOTE_MAX - MIDI_NOTE_MIN + 2 * NOTE_MAP_MARGIN_SEMITONES + 1;

	// ---- Parameter ranges shared by the parameter layout and the modulation clamps -----
	constexpr double PARAM_PITCH_MIN = -24.0;
	constexpr double PARAM_PITCH_MAX = 24.0;
	constexpr double PARAM_SIZE_MIN = 0.02;
	constexpr double PARAM_SIZE_MAX = 3.0;
	constexpr double PARAM_THICKNESS_MIN = 0.0001;
	constexpr double PARAM_THICKNESS_MAX = 0.05;
	constexpr double PARAM_TENSION_MIN = 1.0;
	constexpr double PARAM_TENSION_MAX = 20000.0;
	constexpr double PARAM_UNIT_MIN = 0.0;
	constexpr double PARAM_UNIT_MAX = 1.0;
	constexpr double PARAM_LOSS_MIN = 1e-5;
	constexpr double PARAM_LOSS_MAX = 0.5; // Q = 2: a pillow-stuffed kick, a hand-muted head
	constexpr double PARAM_TILT_MIN = -1.0;
	constexpr double PARAM_TILT_MAX = 1.0;
	constexpr double PARAM_DETUNE_MAX_CENTS = 30.0;
	constexpr double PARAM_FORCE_MIN = 0.1;
	constexpr double PARAM_FORCE_MAX = 20.0;
	constexpr double PARAM_POSITION_MIN = 0.01;
	constexpr double PARAM_POSITION_MAX = 0.99;
	constexpr double MIDI_VELOCITY_HARDNESS_CURVE = 0.75; // hardness rises progressively toward the knob's limit
	constexpr double PARAM_PAN_MIN = -1.0;
	constexpr double PARAM_PAN_MAX = 1.0;
	constexpr double PARAM_PAN_DEFAULT = 0.0; // every module straight ahead of the listener (Anthony's choice, 08/12/2026)

	// ---- Decibels ------------------------------------------------------------------
	constexpr double DB_PER_AMPLITUDE_DECADE = 20.0;

	// ---- Resonator bank ------------------------------------------------------------
	constexpr double MODE_NYQUIST_RATIO = 0.45, MODE_LEAVES_RATIO = 0.42; // of the sample rate: 20.2 kHz at 48 kHz
	constexpr double MODE_BASE_DAMPING = 1.0; // 1/s, supports and air
	constexpr double MIN_DAMPED_OMEGA_SQUARED = 1e-6;
	constexpr double PICKUP_SMOOTHING = 0.005;
	// Safety net (ModularVoice): a module whose output is not finite or reaches this limit has diverged and is
	// silenced alone, and the engine clears the room and the output stage it has filled. It must detect a
	// divergence, never a loud note: the loudest healthy module measured, every body and exciter at full force,
	// full hardness, minimum loss and velocity 1, gives 7.9e4 (a plucked membrane high up), two decades below.
	// The level itself is the output stage's business.
	constexpr double MODULE_DIVERGENCE_LIMIT = 1.0e7;
	constexpr double CENTS_PER_OCTAVE = 1200.0;
	// Output level compensation: a body's velocity is scaled by its modal mass over a reference, so every body
	// answers a given impulse at the same level whatever its size or material (the role of the 0.1 auto-gain).
	// The reference is the effective mass of the 0.1 engine's bodies (about 3e-4 kg after its auto-gain).
	constexpr double OUTPUT_REFERENCE_MASS = 3.0e-4;
	constexpr double OUTPUT_GAIN_MIN = 1e-3;
	constexpr double OUTPUT_GAIN_MAX = 1e6;
	// Modal truncation residual: the modes above the bank answer a force almost at once, as the body's mean
	// drive-point admittance Re Y = n(f) <phi^2> / (4 M), n the modal density per Hz (for a plate it gives
	// 1 / (8 sqrt(D rho h)); Cremer, Heckl &
	// Petersson, Structure-Borne Sound, 2005, ch. 5). Estimated over the bank's top modes, high-passed at its
	// top frequency so it adds only what the bank leaves out: the click of a beater, the edge of a pluck.
	constexpr int RESIDUAL_DENSITY_MODES = 8;

	// ---- Strike (mallet / stick / hammer contact) ----------------------------------------
	// Contact time from a hard stick to a soft felt beater: a fraction of a millisecond to several milliseconds
	// (Fletcher & Rossing, The Physics of Musical Instruments, §19.5; Chaigne & Doutaut, "Numerical simulations
	// of xylophones", JASA 101, 1997). Hertzian impact: contact time ~ v^(-1/5) (Johnson, Contact Mechanics, 1985).
	constexpr double STRIKE_CONTACT_SOFT_SECONDS = 0.006;
	constexpr double STRIKE_CONTACT_HARD_SECONDS = 0.0003;
	constexpr double STRIKE_HERTZ_VELOCITY_EXPONENT = -0.2;
	constexpr double STRIKE_MIN_VELOCITY = 0.05;
	// Of the softening of felt under a light blow, what the hardest stick keeps (felt: up to half of Hardness; estimate).
	constexpr double STRIKE_STICK_GIVE = 0.25;
	// Impulse (N.s) per unit of force knob and velocity; matches the 0.1 engine's strike at 48 kHz.
	constexpr double STRIKE_IMPULSE_SECONDS = 4.34e-4;

	// ---- Pluck (finger or plectrum pushes, then lets go) ----------------------------------
	// The push builds the static deflection; its quick release excites every mode. A finger's flesh rolls off
	// in about a millisecond, a plectrum in tens of microseconds (Fletcher & Rossing §9.3 and §10.2).
	constexpr double PLUCK_PUSH_SOFT_SECONDS = 0.012;
	constexpr double PLUCK_PUSH_HARD_SECONDS = 0.003;
	constexpr double PLUCK_RELEASE_SOFT_SECONDS = 0.0015;
	constexpr double PLUCK_RELEASE_HARD_SECONDS = 0.00005;

	// ---- Bow (stick-slip friction) ------------------------------------------------------
	// Rosin friction falls from static to dynamic with sliding speed: mu = mu_d + (mu_s - mu_d) v0 / (v0 + |dv|)
	// (Smith & Woodhouse, "The tribology of rosin", J. Mech. Phys. Solids 48, 2000). Bow force of a violinist
	// about 0.1-2 N, bow speed 0.05-0.5 m/s (Askenfelt, "Measurement of the bowing parameters", JASA 86, 1989).
	constexpr double BOW_STATIC_FRICTION = 0.8;
	constexpr double BOW_DYNAMIC_FRICTION = 0.35;
	constexpr double BOW_FRICTION_VELOCITY = 0.2;
	constexpr double BOW_NORMAL_FORCE_PER_UNIT = 0.3; // N per unit of the force knob
	constexpr double BOW_SPEED_MIN = 0.05;
	constexpr double BOW_SPEED_MAX = 0.5;
	constexpr double BOW_ATTACK_SECONDS = 0.03;
	constexpr double BOW_RELEASE_SECONDS = 0.06;

	// ---- Jet (flute) -----------------------------------------------------------------------
	// The jet reaches the edge after a delay of about half a period on the fundamental and less to overblow
	// (Coltman, "Jet drive mechanisms in edge tones and organ pipes", JASA 60, 1976; McIntyre, Schumacher &
	// Woodhouse, "On the oscillations of musical instruments", JASA 74, 1983).
	constexpr double JET_DELAY_PERIODS_LOW = 0.5;
	constexpr double JET_DELAY_PERIODS_HIGH = 0.25; // half a period of the octave: overblown
	constexpr int JET_MAX_DELAY_SAMPLES = 4096;
	constexpr double JET_ATTACK_SECONDS = 0.04;
	constexpr double JET_RELEASE_SECONDS = 0.06;
	constexpr double JET_NOISE = 0.08;

	// ---- Reed / lips (pressure-controlled valve) -----------------------------------------------
	// Dimensionless valve: u = zeta (1 - gamma + p) sqrt(|gamma - p|) sign(gamma - p), closed when 1 - gamma + p < 0
	// (Kergomard, "Elementary considerations on reed-instrument oscillations", 1995; Chaigne & Kergomard,
	// Acoustics of Musical Instruments, 2016, ch. 9). Oscillation starts above gamma = 1/3.
	constexpr double REED_GAMMA_MIN = 0.36;
	constexpr double REED_GAMMA_MAX = 0.8;
	constexpr double REED_ZETA_MIN = 0.15;
	constexpr double REED_ZETA_MAX = 0.6;
	// The valve's dynamics live in units of the target velocity, so this scale sets the level and nothing else:
	// calibrated so a reed sounds a tube as loud as Blow at the same force (LevelCalibration test, 02/12/2026).
	constexpr double REED_LEVEL_CALIBRATION = 5.0;
	constexpr double REED_ATTACK_SECONDS = 0.03;
	constexpr double REED_RELEASE_SECONDS = 0.05;
	// The valve is solved against the body's drive point in the same sample (the intersection of the valve
	// characteristic with the load line, as Guillemain, Kergomard & Voinier, "Real-time synthesis of clarinet-like
	// instruments using digital impedance models", JASA 118, 2005): safeguarded Newton inside a bracket that always
	// holds a root. An explicit valve diverges on a heavily damped body.
	constexpr int REED_SOLVER_ITERATIONS = 40;
	constexpr double REED_SOLVER_TOLERANCE = 1e-12; // in units of the target velocity

	// ---- Voice (glottis) -------------------------------------------------------------------------
	// Rosenberg glottal pulse: opening 40 % of the period, closing 8-25 % (pressed to breathy)
	// (Rosenberg, "Effect of glottal pulse shape on the quality of natural vowels", JASA 49, 1971).
	// A choir section sings in unison within about +/-10 cents (Ternstrom, "Choir acoustics", 2003), with
	// vibrato near 5.5 Hz (Sundberg, The Science of the Singing Voice, 1987) and cycle jitter below 1 %.
	constexpr double GLOTTAL_OPENING = 0.40;
	constexpr double GLOTTAL_CLOSING_BREATHY = 0.25;
	constexpr double GLOTTAL_CLOSING_PRESSED = 0.08;
	constexpr int CHOIR_VOICES = 3;
	constexpr double CHOIR_SPREAD_CENTS = 10.0;
	constexpr double VIBRATO_RATE_HZ = 5.5;
	constexpr double VIBRATO_DEPTH_CENTS = 25.0;
	constexpr double GLOTTAL_JITTER = 0.005;
	constexpr double ASPIRATION_NOISE = 0.04;
	constexpr double VOICE_ATTACK_SECONDS = 0.06;

	// ---- Shake (stochastic particle collisions) ----------------------------------------------------
	// PhISEM (Cook, "Physically Informed Sonic Modeling (PhISM)", Computer Music Journal 21(3), 1997): the
	// shaker's energy decays (about 45 ms for a maraca) and sets how hard the grains hit, while each grain keeps
	// colliding at about 21.5 Hz until the grains stop: Cook's simulated maraca kept a roughly constant chance of
	// an audible hit (STK Shakers: a 1/1024 chance per grain and per sample at 22.05 kHz, the hit's level is the
	// shake energy). Grain counts span STK's maraca (25), sekere (64) and cabasa (512).
	constexpr double SHAKE_ENERGY_DECAY_SECONDS = 0.045;
	constexpr double SHAKE_COLLISIONS_PER_GRAIN_HZ = 21.5;
	constexpr int SHAKE_GRAINS_MIN = 4;
	constexpr int SHAKE_GRAINS_MAX = 512;
	// A small grain's Hertzian contact lasts some tens of microseconds to a tenth of a millisecond (contact time
	// grows with size and softness, Johnson, Contact Mechanics, 1985).
	constexpr double SHAKE_COLLISION_SECONDS = 0.0001;

	// ---- Snare unit: snare-side head, strands, and the shell's air between the body and the head -----
	// The body a module plays is the batter head; the strands lie on the snare-side head, which the air enclosed
	// by the shell pushes (Rossing, "The acoustics of percussion instruments", Physics Today 45(3), 1992: the
	// two heads coupled by the air spring). The unit is driven by the body and never acts back on it.
	// Values from Torin & Newton, "Collisions in drum membranes: a preliminary study on a simplified system"
	// (University of Edinburgh, 2014), table 1, unless marked as estimates.
	constexpr double SNARE_HEAD_DIAMETER = 0.3556;	   // m, the standard 14 in snare drum
	constexpr double SNARE_SHELL_DEPTH = 0.1397;	   // m, the standard 5.5 in shell
	constexpr double SNARE_HEAD_THICKNESS = 76e-6;	   // m, 3 mil Mylar, a common snare-side head
	constexpr double SNARE_HEAD_TENSION_DEFAULT = 3000.0; // N/m, Torin & Newton
	constexpr double SNARE_HEAD_TENSION_MIN = 1500.0;	  // N/m, half (estimate of a slack head)
	constexpr double SNARE_HEAD_TENSION_MAX = 6000.0;	  // N/m, double (estimate of a cranked head)
	constexpr double SNARE_HEAD_DECAY = 20.0;			  // 1/s, frequency independent loss, Torin & Newton
	constexpr double SNARE_HEAD_SHAPE = 0.5;			  // the exact ideal membrane (MembraneTopology)
	constexpr double SNARE_HEAD_LOSS_TILT = -1.0;		  // loss slope that makes 1/Q x f constant: one decay for all modes
	constexpr double SNARE_HEAD_LISTEN_POINT = 0.5;
	// The shell's air spring between two pistons: rho c^2 A^2 / V (Fletcher & Rossing, The Physics of Musical
	// Instruments, ch. 18, two-mass model of a two-headed drum), between the mean displacements of the two heads
	// (the volume each sweeps over its area): only their breathing modes move the air. Coupling 1 joins the body
	// with all of it.
	constexpr double SNARE_HEAD_AREA = PI * 0.25 * SNARE_HEAD_DIAMETER * SNARE_HEAD_DIAMETER;
	constexpr double SNARE_SHELL_AIR_STIFFNESS =
		AIR_DENSITY * SPEED_OF_SOUND * SPEED_OF_SOUND * SNARE_HEAD_AREA / SNARE_SHELL_DEPTH; // N/m: A^2 / (A depth)
	constexpr double SNARE_COUPLING_DEFAULT = 1.0; // the drum as built
	constexpr double SNARE_LEVEL_DEFAULT = 1.0;	   // the head as loud as the air drives it

	// Strands: steel strings across the head (Torin & Newton model one as a stiff string): density 7800 kg/m^3,
	// radius 0.18-0.29 mm, tension 0.2-2 N, loss 2 1/s. A string held at its ends resists a point load with
	// 4 T / L; the part of a strand that follows one contact point is its share of the strand's mass.
	constexpr int SNARE_STRAND_COUNTS[] = {8, 12, 16, 20, 24, 30, 42}; // sets on the market
	constexpr int SNARE_STRAND_COUNT_CHOICES = 7;
	constexpr int SNARE_STRAND_DEFAULT_CHOICE = 3; // 20 strands, the usual set for a 14 in drum
	constexpr int SNARE_STRANDS_MAX = 42;
	constexpr double SNARE_STRAND_DENSITY = 7800.0;		 // kg/m^3
	constexpr double SNARE_STRAND_RADIUS = 0.235e-3;	 // m, middle of the range
	constexpr double SNARE_STRAND_LENGTH = 0.33;		 // m, 13 in strands under a 14 in head (estimate)
	constexpr double SNARE_STRAND_TENSION_MIN = 0.2;	 // N, strainer eased
	constexpr double SNARE_STRAND_TENSION_MAX = 2.0;	 // N, strainer tight
	constexpr double SNARE_STRAND_DECAY = 2.0;			 // 1/s
	constexpr double SNARE_STRAND_TENSION_SPREAD = 0.25; // strands of a set differ by +/- this (estimate)
	constexpr double SNARE_PRELOAD_MAX = 0.001;			 // m: the strainer lifts the strands this far into the head at full tension (estimate)
	// Contact: one-sided power law F = K eta^alpha (Hertz, alpha = 3/2), as in the collision models of Bilbao,
	// Torin & Chatziioannou, "Numerical modeling of collisions in musical instruments", Acta Acustica 101(1), 2015.
	constexpr double SNARE_CONTACT_STIFFNESS = 4.5e7; // N/m^alpha, estimate (a few um under full load)
	constexpr double SNARE_CONTACT_EXPONENT = 1.5;	  // Hertz
	// The strands lie across the head and touch it along their whole length (Torin, Hamilton & Bilbao,
	// "An energy conserving finite difference scheme for the simulation of collisions in snare drums", DAFx 2014):
	// each strand touches the head at one of these points of its listening line, where the head moves its own way.
	// Their first slap is almost coherent, then their motion turns chaotic.
	constexpr int SNARE_CONTACT_POINTS = 4;
	// A strainer's lever travels its full throw in a fraction of a second: the strainer follows the knob at this
	// speed, the strands keeping their place, so turning it never slaps them into the head (estimate).
	constexpr double SNARE_STRAINER_SECONDS = 0.05;
	// The unit fades in when its strainer leaves 0 and out when it comes back to it, so it never cuts its head off.
	constexpr double SNARE_UNIT_FADE_SECONDS = SNARE_STRAINER_SECONDS;
	constexpr int SNARE_REST_ITERATIONS = 32;
	constexpr int SNARE_REST_REFINE_ITERATIONS = 3; // Newton steps from the last rest penetration while it moves
	// Implicit contact solve (Newton): a few iterations from the warm start; the tolerance sits far below the
	// strands' rest penetration (a fraction of a micrometre).
	constexpr int SNARE_SOLVER_ITERATIONS = 12;
	constexpr double SNARE_SOLVER_TOLERANCE = 1e-13;  // m
	constexpr double SNARE_GRADIENT_MIN_STEP = 1e-14; // m: below, the discrete gradient is taken at the midpoint

	// ---- Self-sustained drive: the player adapts to the instrument --------------------------------
	// Jet, reed and voice aim at the velocity a strike of the same force would give the body, and drive it
	// with a loop gain above one against the damping resistance of its lowest mode, so they speak on any body.
	constexpr double SUSTAINED_LEVEL_RATIO = 0.25; // -12 dB below a strike's crest
	constexpr double MIN_DRIVE_COUPLING = 0.01;	   // an exciter on a node of the lowest mode still speaks
	constexpr double JET_LOOP_GAIN = 4.0;
	constexpr double REED_LOOP_GAIN = 12.0;
	// How a bore must be cut for the drone of the lips on it to play the note: they sound a little under its resonance, at
	// the pitch where they are easiest to hold.
	constexpr double LIPS_PULL_SEMITONES = -0.45;
	constexpr double LIPS_MIN_MODE_RATIO = 1.1; // skip detuned members of the first doublet
	constexpr int LIPS_BORE_MODES = 128; // of a bore they blow into: a drone is heard far above its first resonances
	constexpr double LIPS_NARROWEST_BORE = 0.0058; // m, radius of a trumpet's tube: lips do not buzz into a straw
	constexpr double LIPS_CALL_INTERVAL = 7.0;
	constexpr double LIPS_CALL_MAX = 24.0, LIPS_CRY_MAX = 48.0; // semitones: under the drone, and over it, where dingoes howl
	// Knobs of 0.6.3 and before, kept for the sounds that hold them (PresetState): the mouth has organs now.
	constexpr auto LIPS_MOUTH_ID = "lip_mouth", LIPS_AMOUNT_ID = "lip_amount", LIPS_VOWEL_ID = "lip_vowel";
	constexpr auto LIPS_SHUT_ID = "lip_shut", LIPS_SHUT_NAME = "P";
	constexpr auto LIPS_MOUTH_NAME = "Mouth Size";
	constexpr auto LIPS_PHONATION_ID = "lip_phonation", LIPS_DIDJ_ID = "lip_didj";
	constexpr double LIPS_AMOUNT_DEFAULT = 0.6, LIPS_VOWEL_DEFAULT = 0.25, LIPS_MOUTH_DEFAULT = 0.5;
	constexpr double VOICE_DRIVE_GAIN = 2.0;
	constexpr double BOW_SLIP_SMOOTHING_VELOCITY = 0.002; // m/s over which friction reverses
	constexpr unsigned EXCITER_NOISE_SEED = 7919;

	// ---- LFO -----------------------------------------------------------------------
	constexpr int LEGACY_LFO_SLOTS = 4;
	constexpr int LFOS_PER_MODULE = 8;
	constexpr double LFO_RATE_MIN = 0.05, LFO_RATE_MAX = 20.0;
	constexpr double LFO_RATE_OCTAVES = 3.0;
	constexpr int LFO_DIVISION_SWING = 4;
	constexpr double LFO_MIN_DEPTH = 0.001;
	constexpr int LFO_CONTROL_INTERVAL_SAMPLES = 32;
	constexpr unsigned LFO_CHAOS_SEED = 1337;
	constexpr double LFO_RATIO_DEPTH = 0.5;	   // multiplicative targets (tension, size, thickness, loss, force)
	constexpr double LFO_UNIT_DEPTH = 0.5;	   // 0..1 targets (shape, hardness)
	constexpr double LFO_POSITION_DEPTH = 0.3;
	constexpr double LFO_PITCH_DEPTH_SEMITONES = 12.0;
	static_assert(NOTE_MAP_MARGIN_SEMITONES >= PARAM_PITCH_MAX + LFO_PITCH_DEPTH_SEMITONES &&
					  NOTE_MAP_MARGIN_SEMITONES >= -PARAM_PITCH_MIN + LFO_PITCH_DEPTH_SEMITONES,
				  "the note map must cover every note shifted by the pitch knob and the pitch LFO");
	constexpr double LFO_TILT_DEPTH = 1.0;
	constexpr double LFO_PAN_DEPTH = 0.8;

	// ---- Voice ---------------------------------------------------------------------
	// Bridge spring stiffness at full sympathy and perfect impedance match, as a fraction of the softer body's
	// fundamental stiffness: well below 1 so the explicitly coupled bodies stay stable.
	constexpr int ANSWER_KEY = 60; // of an instrument that answers and has not been played yet
	constexpr double ANSWERING_HOLD = 6.0; // threads at full strength: more notes than that share them on the instrument that answers
	constexpr double SYMPATHY_STIFFNESS_RATIO = 0.05;
	// Damper on release at Damper = 1: about -60 dB in 0.14 s, a piano damper felt (Fletcher & Rossing §12.6).
	constexpr double DAMPER_MAX_DECAY = 50.0; // 1/s
	constexpr float DEFAULT_DAMPER = 0.25f;
	constexpr double VOICE_STEAL_FADE_SECONDS = 0.03; // of a note that gives way to another
	constexpr double VOICE_HEARD_SECONDS = 0.1;		 // over which the loudness of a note is followed down
	constexpr double SOUND_CHANGE_FADE_SECONDS = 0.03; // notes of an instrument another preset replaces
	constexpr double BODY_TURN_SECONDS = 0.01;		   // a body under a note goes as long before another takes its place, which takes as long to come
	constexpr double SILENCE_MIN_AGE_SECONDS = 0.1;
	constexpr double SILENCE_HOLD_SECONDS = 0.12; // continuous silence, not a waveform's zero crossing
	// The tail told to the host: endless. The plugin plays its own sequencer on the host's transport, which no
	// input of the host wakes, and Bitwig suspends an instrument silent past its tail until its track is clicked
	// (as GRM Hand Pan and GRM Guitar).
	constexpr double HOST_TAIL_SECONDS = std::numeric_limits<double>::infinity();
	// -120 dBFS once MASTER_HEADROOM_DB is applied: well under any audible level or 20-bit noise floor.
	constexpr double SILENCE_THRESHOLD = 1e-4;
	constexpr double RIG_REST_SECONDS = 0.5;  // a silent soundboard and its sympathetic wires, no note on them
	constexpr double ROOM_REST_SECONDS = 2.0; // longer than any path or delay line of the largest room

	// ---- Master stage --------------------------------------------------------------
	// Headroom before the master stage, so a typical note lives in the transparent region and only big
	// hits and dense chords lean into the warm saturation. Measured on 02/12/2026 (LevelCalibration test): a
	// single note at the default force and full velocity peaked between +3 and +16 dBFS before this stage with
	// -6 dB, so everything was crushed; -30 dB brings the loudest bodies (plate, bell) near -8 dBFS.
	// Applied before the room, which then works at the output's scale (the room is linear, so the order does not
	// change the sound); the master level, applied after it, still moves the whole tail at once.
	constexpr double MASTER_HEADROOM_DB = -40.0;
	constexpr double ROOM_REST_LEVEL = SILENCE_THRESHOLD * 0.01; // the same threshold after that headroom
	constexpr double OUTPUT_COMPRESSOR_THRESHOLD = 0.7; // -3 dBFS
	constexpr double OUTPUT_COMPRESSOR_RATIO = 2.0;
	constexpr double OUTPUT_COMPRESSOR_ATTACK_SECONDS = 0.005;
	constexpr double OUTPUT_COMPRESSOR_RELEASE_SECONDS = 0.150;
	constexpr double OUTPUT_TUBE_DRIVE = 0.6;  // curvature of the saturation
	constexpr double OUTPUT_TUBE_BIAS = 0.25;  // operating point offset: asymmetry, even harmonics
	constexpr double OUTPUT_DC_CUTOFF_HZ = 5.0;
	constexpr double OUTPUT_CEILING_KNEE = 0.7; // transparent below
	constexpr double OUTPUT_CEILING = 0.98;	   // the output approaches it, never reaches it

	// ---- Room ----------------------------------------------------------------------
	constexpr double ROOM_SIZE_MIN = 2.0;	   // m, width of the smallest room (coup_room)
	constexpr double ROOM_SIZE_MAX = 50.0;	   // m, width of the largest room
	constexpr double ROOM_SIZE_DEFAULT = 8.0; // m
	// Bounds of a surface's absorption coefficient. No material in SurfaceMaterialLibrary absorbs less than the
	// minimum (RoomMaterials test): the decay all-passes' memory is allocated for the longest reverberation it allows.
	constexpr double ROOM_ABSORPTION_MIN = 0.01;
	constexpr double ROOM_ABSORPTION_MAX = 1.0;
	// Share of the floor covered by furnishing (coup_furnish), absorbing in place of the floor's material.
	constexpr double ROOM_FURNISHING_MIN = 0.0;
	constexpr double ROOM_FURNISHING_MAX = 1.0;
	constexpr double ROOM_FURNISHING_DEFAULT = 0.3;
	// Each module's distance from the listener (mN_distance), in metres. The source stays inside the room: the solver
	// holds it ROOM_SOURCE_WALL_CLEARANCE short of the wall it faces (RoomGeometry::sourceDistanceLimit).
	constexpr double ROOM_SOURCE_DISTANCE_MIN = 0.25;
	constexpr double ROOM_SOURCE_DISTANCE_MAX = 30.0; // beyond the farthest wall of the largest room
	constexpr double ROOM_SOURCE_DISTANCE_DEFAULT = 0.5;
	constexpr const char *ROOM_KEY_ID = "coup_room_key";
	constexpr const char *ROOM_ON_ID = "coup_room_on";
	constexpr const char *STEM_ROOM_ID = "stem_room"; // per module: its separate output carries the room
	constexpr double ROOM_SWITCH_SECONDS = 0.02; // from the room to the dry sound and back
	constexpr const char *ROOM_KEY_DEPTH_ID = "coup_room_key_depth";
	constexpr const char *ROOM_KEY_PHASE_ID = "coup_room_key_phase";
	constexpr double ROOM_KEY_HALF_TURN = 180.0;
	constexpr int ROOM_KEY_PERIOD = MIDI_KEY_COUNT;
	constexpr double ROOM_KEY_DEPTH_DEFAULT = 0.65;
	constexpr double ROOM_KEY_SPAN = static_cast<double>(ROOM_KEY_PERIOD) / NUM_MODULES;
	// Blend quadratic and quartic exponents for a gently rounded plateau, half height at each zone boundary.
	constexpr double ROOM_KEY_CURVATURE = 0.15;
	constexpr int ROOM_KEY_INTERVALS = 12; // Log-spaced source positions between the listener and the wall.
	constexpr double ROOM_KEY_FADE_SECONDS = 0.02;
	constexpr double ROOM_SOURCE_WALL_CLEARANCE = 0.25;
	// The listener sits in the middle of the room's width (left and right are mirror images), a quarter of its depth
	// from the back wall, facing the rest of it. A module's pan is its azimuth: -1 hard left (-90 degrees), +1 hard
	// right.
	constexpr double ROOM_LISTENER_DEPTH_SHARE = 0.25;
	constexpr double ROOM_PAN_AZIMUTH_DEGREES = 90.0;
	// Ears and sources at the receiver height of ISO 3382-1:2009 (sect. 5.2.3: 1.2 m, a seated listener's ears); the
	// sources share it, so a module's distance stays the horizontal one its pan points along.
	constexpr double ROOM_EAR_HEIGHT = 1.2;
	// Early reflections: the image sources of a rectangular room (Allen & Berkley, JASA 65(4), 1979) up to this
	// order. A shoebox has 6 images of order 1 and 18 of order 2 (two reflections on one axis: 2 per axis; one on
	// each of two axes: 4 per pair of axes). Beyond, the feedback delay network's diffuse field takes over.
	constexpr int ROOM_REFLECTION_ORDER = 2;
	constexpr int ROOM_IMAGE_SOURCES = 24;
	// What a source feeds the network: the network's level (wet) is scaled for the mean of a centred module's two
	// outputs, s / sqrt(2) for a source s; a source feeds it at that level wherever it is panned.
	constexpr double ROOM_LATE_FEED_GAIN = 1.0 / SQRT2;
	constexpr double ROOM_DEPTH_RATIO = 0.75;
	constexpr double ROOM_MIN_HEIGHT = 2.4;
	constexpr double ROOM_HEIGHT_RATIO = 0.35;
	constexpr double ROOM_CRITICAL_DISTANCE_CONSTANT = 0.057;
	constexpr double ROOM_RT60_DECADES = 3.0;
	// Feedback delay network: with fewer than about 16 lines the reflections build up too slowly and the tail
	// sounds grainy or metallic (Dal Santo et al., EURASIP J. Audio Speech Music Process. 2025; Schlecht & Habets,
	// "Scattering in feedback delay networks", 2020). Measured on 08/12/2026 with the former 4 lines: 220
	// reflections/s at 200-300 ms in the 50 m room, where a real room has about 1400/s (4 pi c^3 t^2 / V).
	constexpr int ROOM_LINES = 16;
	constexpr double ROOM_INPUT_GAIN = 0.25; // 1 / sqrt(ROOM_LINES): the input's energy split evenly over the lines
	static_assert(ROOM_LINES == 16, "ROOM_INPUT_GAIN and the fast Hadamard transform assume 16 lines");
	// One line stands for one free path between two walls: lengths average the mean free path 4V/S, spread
	// geometrically over this ratio (longest / shortest). Shorter lines would ring metallic (Fagerstrom et al.,
	// DAFx 2020), a narrower spread would let the lines' echoes coincide.
	constexpr double ROOM_LINE_SPAN = 3.0;
	constexpr int ROOM_LINE_MARGIN = 4; // samples beyond the longest line: interpolation and the prime search
	// Input diffusion: four Schroeder all-pass filters decorrelate the input before the network, so the recirculation
	// is never heard as cyclic events on percussive sounds (Dattorro, "Effect Design Part 1", J. Audio Eng. Soc. 45(9),
	// 1997, section 1.3.1, Fig. 1 and Table 1: delays at 29 761 Hz, input diffusion 1 = 0.750, 2 = 0.625).
	constexpr int ROOM_DIFFUSERS = 4;
	constexpr double ROOM_DIFFUSER_REFERENCE_RATE = 29761.0;
	constexpr double ROOM_DIFFUSER_DELAYS[ROOM_DIFFUSERS] = {142.0, 107.0, 379.0, 277.0};
	constexpr double ROOM_DIFFUSER_GAINS[ROOM_DIFFUSERS] = {0.750, 0.750, 0.625, 0.625};
	// Dattorro's diffusers ring for about 0.2 s, made for a long plate: in a short room they would outlast it
	// (measured on 08/12/2026, RoomReverbTime test: 0.16-0.21 s instead of 0.05 s in the 2 m room at absorption 1).
	// Each diffuser's own decay is held to this share of the room's shortest reverberation time.
	constexpr double ROOM_DIFFUSER_DECAY_SHARE = 0.25;
	// Modal density: a reverberator sounds natural only with at least 0.15 T60 modes per Hz, so the delays of its
	// loops must sum to 0.15 T60 fs samples (Schroeder & Logan, "Colorless artificial reverberation", JAES 9,
	// pp. 192-197, 1961, as given by J. O. Smith, Physical Audio Signal Processing, "Mode Density Requirement"). Sixteen lines of the mean
	// free path give 7.7 alpha times that: too few below alpha = 0.13 (measured on 09/12/2026, RoomColoration test:
	// 9.1 dB of pure-tone spread in the live 2 m room). Each line's decay all-pass adds the order that is missing,
	// as dense echoes rather than a longer, grainier line (Dattorro, "Effect Design Part 1", 1997, sect. 1.3.1:
	// the tank's decay diffusers).
	constexpr double ROOM_MODAL_DENSITY_SECONDS = 0.15;
	constexpr double ROOM_DECAY_DIFFUSER_GAIN = 0.50; // Dattorro's "decay diffusion 2"
	// Shortest decay all-pass, as a share of its line: Dattorro's smallest, 672 / 4453 samples (decay diffuser 1).
	constexpr double ROOM_DECAY_DIFFUSER_MIN_RATIO = 672.0 / 4453.0;
	constexpr double ROOM_DECAY_DIFFUSER_MIN_LENGTH = 1.0; // samples: the all-pass's feedback is never delay-free
	// How a length changes under a sound (GlidingLength): the share of what is left it covers in a sample, the share of that speed it
	// gathers in one (four times as much and more: it never goes too far), and its limit, in speeds of sound: 22 m in a quarter of a second.
	constexpr double ROOM_LENGTH_SMOOTHING = 0.0005, ROOM_LENGTH_GATHERING = 0.0025, ROOM_FASTEST_MOVE = 0.25;
	constexpr double ROOM_LENGTH_SETTLED = 1e-7; // samples
	constexpr double ROOM_LOSS_SMOOTHING = 0.001;
	constexpr int ROOM_LOSS_TURN = 1024; // samples walls take to become others under a sound
	constexpr double ROOM_MIN_SMOOTHED_LENGTH = 64.0;
	// Below one, the feedback alone keeps the network stable: no clipping inside the loop, the room stays linear
	// (measured on 08/12/2026, RoomLinearity test: the former clamp at 3.0 turned the tail of loud notes into
	// distortion, residual -2 to -10 dB). A value that is not finite is still caught by the engine's safety net.
	// The loop gain per pass stays this far below one at every frequency, verified on a dense grid after design.
	// The former 0.985 (-0.131 dB) capped a short line's reverberation (97 samples: 0.93 s at most), 10 % short in the
	// live 2 m room (measured on 08/12/2026); stability only needs the gain below one, with a margin for the
	// equalizer between the checked frequencies.
	constexpr double ROOM_MAX_LOOP_GAIN_DB = -0.01;
	constexpr int ROOM_STABILITY_CHECK_POINTS = 1024; // log-spaced, 10 Hz to Nyquist: about 80 per octave

	// ---- Room absorption per octave band ---------------------------------------------
	// Each line's loss follows the room's reverberation time per band, -60 L / (fs T60(f)) dB per pass (Jot &
	// Chaigne, AES Convention 90, 1991), with an accurate cascade graphic equalizer: one modified Orfanidis
	// band filter per octave (Valimaki & Liski 2017, as given by Valimaki & Ramo, IEEE/ACM TASLP 27(12), 2019,
	// eq. 2-10: centres, bandwidths, 30 % leakage, 17 dB prototype), with the dense design grid, high shelf and
	// T60-relative weighting of Prawda, Valimaki & Schlecht (DAFx 2019).
	constexpr int ROOM_BANDS = 10;
	constexpr double ROOM_BAND_CENTRES_HZ[ROOM_BANDS] = {31.25, 62.5, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0};
	constexpr double ROOM_BAND_WIDTH_RATIOS[ROOM_BANDS] = {1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.395, 1.170, 0.760};
	constexpr double GEQ_EDGE_GAIN_PROPORTION = 0.30; // c: share of a band's dB gain at its neighbours' centres
	constexpr double GEQ_PROTOTYPE_GAIN_DB = 17.0;
	// ACGE's first estimate is accurate to about 1 dB; Gauss-Newton steps on the actual responses refine it. A
	// line's loss per pass is only a few dB, so 1 dB would be up to 30 % of its reverberation time; 10 steps bring
	// every line within 3 % (measured on 09/12/2026, GraphicEqualizer test).
	constexpr int GEQ_ITERATIONS = 10;
	// Design points per octave, from the lowest band centre to the highest. ACGE uses 2 (centres and midpoints);
	// a dense grid (Prawda, Valimaki & Schlecht, DAFx 2019: 100 points) also holds the response between them.
	constexpr int GEQ_POINTS_PER_OCTAVE = 6;
	// Design points beyond the highest band centre (a third of an octave): without them nothing holds the response
	// between 16 kHz and Nyquist, where it may rise above the stability ceiling. Points at or above Nyquist are
	// left out of the fit.
	constexpr int GEQ_POINTS_ABOVE_TOP = 2;
	// After the band filters, a first-order high shelf (Prawda, Valimaki & Schlecht, DAFx 2019, sect. 2.2): the
	// air's loss grows as f^2 in dB, steeper at the top than any band filter's flank can follow. Its gain is fitted
	// with the bands'.
	constexpr int ROOM_EQ_SECTIONS = ROOM_BANDS + 1;
	constexpr double GEQ_SHELF_CROSSOVER_HZ = 20200.0; // found experimentally by Prawda et al. (sect. 2.2)
	constexpr int ROOM_REFERENCE_BAND = 5; // 1 kHz: the band the reverberant level is scaled at
	// The equalizer is accurate to about 1-2 % of its range: in a very live room a line loses only tenths of a dB
	// per pass at low frequencies while the air takes 12 dB at 16 kHz, so 0.1 dB of error became 28 % of the bass
	// reverberation time (measured on 08/12/2026). A one-pole low-pass per line (Jot & Chaigne's own absorption
	// filter) takes the steep high-frequency slope, fitted between these two bands; the equalizer corrects the rest.
	constexpr int ROOM_LOWPASS_LOW_BAND = 2;  // 125 Hz
	constexpr int ROOM_LOWPASS_HIGH_BAND = 8; // 8 kHz

	// ---- Room surface materials (SurfaceMaterialLibrary) ------------------------------
	// Published tables give octave bands from 125 Hz to 8 kHz (sometimes 4 kHz): they start at this room band. Below
	// it, and above a material's last measured band, the nearest measured value is held.
	constexpr int SURFACE_TABLE_BANDS = 7;
	constexpr int SURFACE_TABLE_FIRST_ROOM_BAND = 2; // 125 Hz
	static_assert(SURFACE_TABLE_FIRST_ROOM_BAND + SURFACE_TABLE_BANDS <= ROOM_BANDS, "the table must fit in the room's bands");

	// ---- Air absorption (ISO 9613-1:1993, as given by Sengpiel, sengpielaudio.com/AirdampingFormula.htm) --------
	// Pure-tone attenuation in dB/m; at 20 degC, 50 % RH it gives 4.66 dB/km at 1 kHz, 29.7 at 4 kHz, 105 at 8 kHz.
	constexpr double AIR_TEMPERATURE_K = 293.15;		 // 20 degC
	constexpr double AIR_RELATIVE_HUMIDITY = 50.0;		 // %
	constexpr double AIR_PRESSURE_KPA = 101.325;		 // 1 atm
	constexpr double AIR_REFERENCE_TEMPERATURE_K = 293.15; // To
	constexpr double AIR_TRIPLE_POINT_K = 273.16;		 // To1
	constexpr double AIR_REFERENCE_PRESSURE_KPA = 101.325; // pr
	constexpr double AIR_SATURATION_A = -6.8346, AIR_SATURATION_EXPONENT = 1.261, AIR_SATURATION_B = 4.6151;
	constexpr double AIR_OXYGEN_BASE = 24.0, AIR_OXYGEN_SCALE = 4.04e4, AIR_OXYGEN_NUM = 0.02, AIR_OXYGEN_DEN = 0.391;
	constexpr double AIR_NITROGEN_BASE = 9.0, AIR_NITROGEN_SCALE = 280.0, AIR_NITROGEN_EXPONENT = -4.170;
	constexpr double AIR_CLASSICAL = 1.84e-11;
	constexpr double AIR_OXYGEN_STRENGTH = 0.01275, AIR_OXYGEN_TEMPERATURE = 2239.1;
	constexpr double AIR_NITROGEN_STRENGTH = 0.1068, AIR_NITROGEN_TEMPERATURE = 3352.0;
	constexpr double AIR_DB_PER_NEPER = 8.686;
	// Intensity attenuation m (1/m) from a level attenuation a (dB/m): m = a / (10 log10 e).
	constexpr double DB_PER_INTENSITY_NEPER = 4.343;
}
