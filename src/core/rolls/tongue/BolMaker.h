// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <vector>
#include "core/rolls/tongue/VerseMaker.h"

namespace instrument
{
	// What tabla players say before they play: a stroke, a syllable, a note. Cycles that are handed down, taken by the bar they are as long as, with
	// runs where the notes are quick and a last phrase that falls on dha.
	class BolMaker
	{
	public:
		// `beats`: in a bar. Empty for the lines that stay.
		static std::vector<std::vector<SungWord>> draw(const std::vector<VerseMaker::Line> &lines, int beats, std::uint32_t seed);
	};
}
