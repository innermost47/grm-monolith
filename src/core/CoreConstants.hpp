// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <limits>

namespace instrument
{
	// ---- Mathematics ---------------------------------------------------------------
	constexpr double PI = 3.14159265358979323846;
	// Bessel functions (core/Bessel.h): trapezoidal points of Bessel's integral, exact to double precision up to
	// order 10 and argument 15 (the membrane's modes).
	constexpr int BESSEL_QUADRATURE_POINTS = 32;
	constexpr double SQRT2 = 1.41421356237309504880;

	// ---- Engine layout -------------------------------------------------------------
	constexpr int NUM_MODULES = 4;
	inline constexpr const char *MODULE_NAMES[NUM_MODULES] = {"Alpha", "Beta", "Gamma", "Delta"};
	constexpr int MODES_PER_MODULE = 32;
	constexpr int MAX_RAW_MODES = 64;
	constexpr int MAX_VOICES = 8;	   // polyphony
	constexpr int VOICE_POOL_SIZE = 10; // spare voices let a stolen voice fade out instead of clicking

	// ---- Sequencer -----------------------------------------------------------------
	constexpr int SEQ_STEPS = 16;
	constexpr int SEQ_TRACKS = 4;
	constexpr double SEQ_STEP_IN_QUARTERS = 0.25;
	constexpr double SEQ_STEPS_PER_QUARTER = 4.0;
	constexpr double SECONDS_PER_MINUTE = 60.0;
	constexpr double SCHEDULER_JUMP_TOLERANCE_SAMPLES = 1.0;
	constexpr int MAX_STEP_EVENTS_PER_BLOCK = 64;
	constexpr float SEQ_MIN_BPM = 20.0f;
	constexpr float SEQ_MAX_BPM = 300.0f;
	constexpr int SEQ_NOTE_MIN = 24;  // C0 (C3 = 60): the notes a step can hold, from the grid, the wheel or a transposition
	constexpr int SEQ_NOTE_MAX = 107; // B5
	constexpr double SEQ_RANDOM_SLIDE_CHANCE = 0.2; // share of the gated steps a random pattern ties to the next one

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

	// ---- Note map: one solved body per semitone, wide enough for every note, pitch knob and pitch LFO ------
	constexpr int MIDI_NOTE_MIN = 0;
	constexpr int MIDI_NOTE_MAX = 127;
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
	constexpr double PARAM_PAN_MIN = -1.0;
	constexpr double PARAM_PAN_MAX = 1.0;

	// ---- Decibels ------------------------------------------------------------------
	constexpr double DB_PER_AMPLITUDE_DECADE = 20.0;

	// ---- Resonator bank ------------------------------------------------------------
	constexpr double MODE_NYQUIST_RATIO = 0.45;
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
	constexpr double VOICE_RELEASE_SECONDS = 0.12;

	// ---- Shake (stochastic particle collisions) ----------------------------------------------------
	// PhISEM (Cook, "Physically Informed Sonic Modeling (PhISM)", Computer Music Journal 21(3), 1997): the
	// shaker's energy decays (about 45 ms for a maraca), each grain collides at about 21.5 Hz at full energy.
	constexpr double SHAKE_ENERGY_DECAY_SECONDS = 0.045;
	constexpr double SHAKE_COLLISIONS_PER_GRAIN_HZ = 21.5;
	constexpr int SHAKE_GRAINS_MIN = 4;
	constexpr int SHAKE_GRAINS_MAX = 64;
	constexpr double SHAKE_RESHAKE_HZ = 6.0;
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
	constexpr double VOICE_DRIVE_GAIN = 2.0;
	constexpr double BOW_SLIP_SMOOTHING_VELOCITY = 0.002; // m/s over which friction reverses
	constexpr unsigned EXCITER_NOISE_SEED = 7919;

	// ---- LFO -----------------------------------------------------------------------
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
	constexpr double SYMPATHY_STIFFNESS_RATIO = 0.05;
	// Damper on release at Damper = 1: about -60 dB in 0.14 s, a piano damper felt (Fletcher & Rossing §12.6).
	constexpr double DAMPER_MAX_DECAY = 50.0; // 1/s
	constexpr double VOICE_STEAL_FADE_SECONDS = 0.003;
	constexpr double SILENCE_MIN_AGE_SECONDS = 0.1;
	// The tail told to the host: endless. The plugin plays its own sequencer on the host's transport, which no
	// input of the host wakes, and Bitwig suspends an instrument silent past its tail until its track is clicked
	// (as GRM Hand Pan and GRM Guitar).
	constexpr double HOST_TAIL_SECONDS = std::numeric_limits<double>::infinity();
	constexpr double SILENCE_THRESHOLD = 1e-5;

	// ---- Master stage --------------------------------------------------------------
	// Headroom before the master stage, so a typical note lives in the transparent region and only big
	// hits and dense chords lean into the warm saturation. Measured on 02/12/2026 (LevelCalibration test): a
	// single note at the default force and full velocity peaked between +3 and +16 dBFS before this stage with
	// -6 dB, so everything was crushed; -30 dB brings the loudest bodies (plate, bell) near -8 dBFS.
	constexpr double MASTER_HEADROOM_DB = -30.0;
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
	constexpr int ROOM_LINES = 4;
	constexpr int ROOM_MAX_DELAY = 192000;
	constexpr double ROOM_DEPTH_RATIO = 0.75;
	constexpr double ROOM_MIN_HEIGHT = 2.4;
	constexpr double ROOM_HEIGHT_RATIO = 0.35;
	constexpr double ROOM_LISTENER_DISTANCE = 2.0;
	constexpr double ROOM_CRITICAL_DISTANCE_CONSTANT = 0.057;
	constexpr double ROOM_AIR_CUTOFF_HZ = 10000.0;
	constexpr int ROOM_MIN_LINE_LENGTH = 17;
	constexpr double ROOM_RT60_DECADES = 3.0;
	constexpr double ROOM_LINE_SPREAD[ROOM_LINES] = {1.0, 1.31, 1.71, 2.13};
	// Input distribution: equal magnitude on every line and an eigenvector of the 4x4 Hadamard feedback
	// matrix (H * b = b), so the energy stays evenly spread over all lines at every recirculation.
	// Output taps follow the input signs so both channels sum their lines coherently (orthogonal, equal norm),
	// and pair a short with a long line on each side so both channels see the same total delay length.
	constexpr double ROOM_INPUT_GAINS[ROOM_LINES] = {1.0, 1.0, 1.0, -1.0};
	constexpr double ROOM_LEFT_TAPS[ROOM_LINES] = {1.0, 0.0, 0.0, -1.0};
	constexpr double ROOM_RIGHT_TAPS[ROOM_LINES] = {0.0, 1.0, 1.0, 0.0};
	constexpr double ROOM_DIRECT_DELAY_SMOOTHING = 0.002;
	constexpr double ROOM_LINE_LENGTH_SMOOTHING = 0.0005;
	constexpr double ROOM_FEEDBACK_SMOOTHING = 0.001;
	constexpr double ROOM_LOOP_LOWPASS = 0.7;
	constexpr double ROOM_LOOP_DC_RATE = 0.01;
	constexpr double ROOM_MIN_SMOOTHED_LENGTH = 64.0;
	constexpr double ROOM_MAX_FEEDBACK = 0.985;
	constexpr double ROOM_LINE_LIMIT = 3.0;
	constexpr double ROOM_MAX_WET = 1.0;
	constexpr double ROOM_DEFAULT_DIRECT_DELAY = 280.0;
}
