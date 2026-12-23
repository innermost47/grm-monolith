// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>
#include "../models/TableFigure.hpp"
#include "LightBoard.h"

namespace instrument::light
{
	// The table of a body moving under its strings: each partial that sounds makes it swing in the shape that the solved modes
	// give it at that pitch. Only the pace is slowed down, for the eye.
	class TableRipple
	{
	public:
		// `figure`: nullptr when there is no table to see.
		void follow(const TableFigure *figure, const LightBoard::Module &light, double time);
		bool moves() const { return !height.empty(); }
		// Light and shade as from a lamp at the upper left, over the free table, the neck above. Null when still.
		juce::Image relief() const;
		// Heights across the strings, -1 to 1, `along` going from the tail (0) to the neck (1). Empty when still.
		std::vector<float> section(float along) const;

	private:
		std::vector<float> height; // of each point of the figure, -1 to 1
	};
}
