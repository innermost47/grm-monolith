// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// ---- Mathematics ---------------------------------------------------------------
	constexpr double PI = 3.14159265358979323846;
	constexpr double SQRT2 = 1.41421356237309504880;

	// ---- Engine layout -------------------------------------------------------------
	constexpr int NUM_MODULES = 4;
	constexpr int MODES_PER_MODULE = 32;
	constexpr int MAX_RAW_MODES = 64;
	constexpr int MAX_VOICES = 8;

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

	// ---- Tuning --------------------------------------------------------------------
	constexpr double A4_FREQUENCY = 440.0;
	constexpr int A4_MIDI_NOTE = 69;
	constexpr double SEMITONES_PER_OCTAVE = 12.0;

	// ---- Physics -------------------------------------------------------------------
	constexpr double SPEED_OF_SOUND = 343.0; // m/s, dry air at 20 degC
	constexpr double AIR_DENSITY = 1.204;	 // kg/m^3, dry air at 20 degC, 1 atm
	constexpr double SABINE_CONSTANT = 0.161;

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
	constexpr double PARAM_LOSS_MAX = 0.05;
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
	constexpr double RESONATOR_OUTPUT_LIMIT = 8.0;
	constexpr double CENTS_PER_OCTAVE = 1200.0;
	// Output level compensation: a body's velocity is scaled by its modal mass over a reference, so every body
	// answers a given impulse at the same level whatever its size or material (the role of the 0.1 auto-gain).
	// The reference is the effective mass of the 0.1 engine's bodies (about 3e-4 kg after its auto-gain).
	constexpr double OUTPUT_REFERENCE_MASS = 3.0e-4;
	constexpr double OUTPUT_GAIN_MIN = 1e-3;
	constexpr double OUTPUT_GAIN_MAX = 1e6;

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

	// ---- Exciters ------------------------------------------------------------------
	constexpr double STRIKE_GAIN = 2.5;
	constexpr double PLUCK_GAIN = 1.2;
	constexpr double BOW_DURATION_SECONDS = 0.070;
	constexpr double BOW_GAIN = 5.0;
	constexpr double BOW_TARGET_VELOCITY = 0.25;
	constexpr double BOW_FRICTION_SOFTNESS = 0.1;
	constexpr double BOW_FRICTION_FALLOFF = 2.0;
	constexpr double BLOW_DURATION_SECONDS = 0.150;
	constexpr double BLOW_GAIN = 4.0;
	constexpr double BLOW_NOISE_GAIN = 0.4;
	constexpr unsigned BLOW_NOISE_SEED = 1337;

	// ---- LFO -----------------------------------------------------------------------
	constexpr double LFO_MIN_DEPTH = 0.001;
	constexpr int LFO_CONTROL_INTERVAL_SAMPLES = 32;
	constexpr unsigned LFO_CHAOS_SEED = 1337;
	constexpr double LFO_RATIO_DEPTH = 0.5;	   // multiplicative targets (tension, size, thickness, loss, force)
	constexpr double LFO_UNIT_DEPTH = 0.5;	   // 0..1 targets (shape, hardness)
	constexpr double LFO_POSITION_DEPTH = 0.3;
	constexpr double LFO_PITCH_DEPTH_SEMITONES = 12.0;
	constexpr double LFO_TILT_DEPTH = 1.0;
	constexpr double LFO_PAN_DEPTH = 0.8;

	// ---- Voice ---------------------------------------------------------------------
	// Bridge spring stiffness at full sympathy and perfect impedance match, as a fraction of the softer body's
	// fundamental stiffness: well below 1 so the explicitly coupled bodies stay stable.
	constexpr double SYMPATHY_STIFFNESS_RATIO = 0.05;
	constexpr double RELEASED_OUTPUT_GAIN = 0.85;
	constexpr double MAX_VOICE_AGE_SECONDS = 30.0;
	constexpr double SILENCE_MIN_AGE_SECONDS = 0.1;
	constexpr double SILENCE_THRESHOLD = 1e-5;

	// ---- Master stage --------------------------------------------------------------
	constexpr double LIMITER_ATTACK_SECONDS = 0.0005;
	constexpr double LIMITER_RELEASE_SECONDS = 0.100;
	constexpr double LIMITER_THRESHOLD = 0.95;
	constexpr double SOFT_CLIP_DRIVE = 1.2;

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
