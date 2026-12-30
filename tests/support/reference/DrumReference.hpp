// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grmtest
{
	// Energy of recorded strokes in each band, in dB of the whole over 300 ms: medians of the recordings listed in
	// tools/drums/stroke_spectra.py, which measured them.
	struct DrumReference
	{
		static constexpr int BANDS = 8;
		static constexpr double EDGES_HZ[BANDS + 1] = {20.0, 150.0, 300.0, 600.0, 1200.0, 2400.0, 4800.0, 9600.0, 16000.0};
		const char *preset;
		const char *stroke;
		int key;
		double db[BANDS];
	};

	constexpr DrumReference DRUM_REFERENCES[] = {
		{"Djembe", "Bass", 48, {-0.5, -15, -13, -18, -25, -30, -40, -47}},
		{"Djembe", "Tone", 50, {-14, -12, -1, -14, -21, -29, -39, -49}},
		{"Djembe", "Slap", 52, {-14, -14, -4, -4, -13, -18, -26, -33}},
		{"Djembe", "Tonpalo", 57, {-20, -31, -1, -10, -16, -22, -32, -42}},
		{"Darbouka", "Doum", 48, {0, -17, -19, -18, -20, -23, -29, -38}},
		{"Darbouka", "Tek", 50, {-12, -18, -4, -3, -11, -18, -23, -33}},
		{"Tabla", "Na", 50, {-24, -20, -12, -4, -5, -12, -19, -28}},
		{"Tabla", "Tin", 52, {-16, -7, -2, -11, -16, -20, -24, -33}},
	};
}
