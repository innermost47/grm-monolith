// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/BreathPlay.hpp"
#include "models/winds/JetDesign.hpp"

// The knobs of a flute beside its pipe: how it is made, then how it is blown. The list, a saved sound and the engine all read them here.
namespace instrument::flutes
{
	template <class Holder>
	struct Knob
	{
		const char *id, *name, *unit;
		double Holder::*value;
		double shown;		 // of the knob, over what the engine counts in
		float least, most;
		bool logarithmic;
	};
	constexpr Knob<JetDesign> JET[] = {
		{"jet_length", "Edge Distance", "mm", &JetDesign::length, 1e3, 2.0f, 30.0f, true},
		{"jet_height", "Jet Height", "mm", &JetDesign::height, 1e3, 0.3f, 4.0f, true},
		{"jet_offset", "Edge Offset", "", &JetDesign::offset, 1.0, 0.0f, 1.0f, false},
		{"jet_edge", "Edge Bite", "", &JetDesign::edge, 1.0, 0.3f, 3.0f, true},
		{"jet_noise", "Jet Noise", "", &JetDesign::noise, 1.0, 0.02f, 5.0f, true},
		{"jet_chiff", "Chiff", "x", &JetDesign::chiff, 1.0, 0.0f, 4.0f, false},
		{"jet_attack", "Attack", "ms", &JetDesign::attack, 1e3, 5.0f, 300.0f, true},
		{"jet_film", "Membrane At", "mm", &JetDesign::membraneAt, 1e3, 0.0f, 400.0f, false},
	};
	constexpr Knob<BreathPlay> PLAY[] = {
		{"blow_lips", "Lip Opening", "", &BreathPlay::lips, 1.0, 0.0f, 1.0f, false},
		{"blow_vibrato", "Vibrato", "%", &BreathPlay::vibrato, 1e2, 0.0f, 50.0f, false},
		{"blow_vibrato_rate", "Vibrato Rate", "Hz", &BreathPlay::vibratoRate, 1.0, 2.0f, 9.0f, false},
		{"blow_vibrato_delay", "Vibrato Delay", "ms", &BreathPlay::vibratoDelay, 1e3, 0.0f, 2000.0f, false},
		{"blow_leap", "Hard Keys Leap", "%", &BreathPlay::leap, 1e2, 0.0f, 100.0f, false},
	};
	constexpr Knob<BreathPlay> SLIDE = {"blow_slide", "Finger Slide", "ms", &BreathPlay::slide, 1e3, 10.0f, 1000.0f, true}; // registered after the others
	constexpr const char *LIPS_ID = PLAY[0].id, *VIBRATO_ID = PLAY[1].id, *LEAP_ID = PLAY[4].id, *FILM_ID = JET[7].id;
	constexpr const char *JET_PREFIX = "jet_", *PLAY_PREFIX = "blow_";
	constexpr const char *PIPES_ID = "jet_pipes", *NATURAL_ID = "jet_natural", *WHEEL_ID = "blow_wheel", *PITCH_WHEEL_ID = "blow_bend";
	constexpr const char *WHEELS[] = {"Pitch vibrato", "Breath"}, *PITCH_WHEELS[] = {"Pitch", "Lip opening"};
}
