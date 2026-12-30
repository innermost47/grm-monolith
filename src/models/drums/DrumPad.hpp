// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>

namespace instrument
{
	// What a player made of one key of a drum: another stroke than the one it has, farther in or out, stronger or weaker, with a
	// firmer or a softer hand, and how loud it is in the mix.
	struct DrumPad
	{
		static constexpr int AS_BUILT = 0, SILENT = 13; // between them, the strokes of the drum from its C to its B

		int stroke = AS_BUILT;
		double place = 0.0; // added to where the stroke lands, 0 centre .. 1 rim
		double force = 1.0; // of the stroke's
		double hardness = 0.0; // -1 the softest there is, 0 the stroke's, 1 the hardest
		double gain = 0.0; // dB, of the very same stroke
	};

	inline constexpr const char *PAD_PREFIX = "pad";
	inline constexpr const char *PAD_STROKE_ID = "stroke", *PAD_PLACE_ID = "place", *PAD_FORCE_ID = "force", *PAD_HARDNESS_ID = "hardness", *PAD_GAIN_ID = "gain";
	inline constexpr int DRUM_PADS = 16, FIRST_PAD_KEY = 36; // C1
	using DrumPads = std::array<DrumPad, static_cast<std::size_t>(DRUM_PADS)>;
}
