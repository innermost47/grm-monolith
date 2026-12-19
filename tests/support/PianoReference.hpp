// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace grmtest::piano
{
	// Fletcher, Blackham & Stratton, Quality of Piano Tones, Tables I and II.
	// Selected observed frequencies (Hz), never the calculated column. See docs/STR-01.md.
	constexpr std::array<int, 8> ORDERS{6, 10, 14, 16, 20, 24, 28, 32};
	constexpr std::array<bool, ORDERS.size()> FIT{false, true, false, true, true, false, true, false};
	constexpr std::array<int, 2> NOTES{21, 31};
	constexpr std::array<double, NOTES.size()> IDEAL_HZ{27.5, 48.6};
	constexpr std::array<double, NOTES.size()> PUBLISHED_B{0.00053, 0.00028};
	constexpr std::array<std::array<double, ORDERS.size()>, NOTES.size()> OBSERVED_HZ{{
		{166, 281, 402, 467, 605, 753, 917, 1094},
		{292, 491, 698, 798, 1024, 1249, 1504, 1763}
	}};

	// Benchmark settings, not physical measurements.
	constexpr int FIRST_KEY = 21;
	constexpr int EXPECTED_WIRES = 229; // 10 singles, 15 pairs, 63 triples
	constexpr int LAST_KEY = 108;
	constexpr std::array<int, 3> VELOCITIES{32, 80, 120};
	constexpr int FULL_VELOCITY = 127;
	constexpr int RELEASE_BLOCK = 48;
	constexpr int END_BLOCK = 2 * RELEASE_BLOCK;
	constexpr int WINDOW_BLOCKS = RELEASE_BLOCK / 4;
	constexpr double HIGH_BAND_HZ = 2000.0;
	constexpr int MIDI_CHANNEL = 1;
	constexpr int PEDAL_CC = 64;
	constexpr std::array<double, 3> MODAL_RATES{44100.0, 48000.0, 96000.0};
	constexpr int IMPULSE_FRAMES = 32;
	constexpr int PAD_SAMPLES = 4096;
	constexpr int CHECK_KEY = 60;
	constexpr int LISTENING_BITS = 24;
	constexpr float LISTENING_TARAB_GAIN_DB = 40.0f; // demo setting near the measured RMS offset
	constexpr float LISTENING_PEAK_DBFS = -1.0f; // offline playback only, after all measurements
	// Regression snapshots from the first STR-01 solve. Numerical tolerances only.
	constexpr std::array<double, NOTES.size()> EXPECTED_B{0.000525579389, 0.000272665260};
	constexpr double B_TOLERANCE = 1e-8;
	constexpr double UNIT_WEIGHT = 1.0;
	constexpr double INITIAL_B = 1e-4; // numerical starting point only
}
