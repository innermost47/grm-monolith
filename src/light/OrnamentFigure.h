// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "models/light/SoundLight.hpp"

namespace instrument::light
{
	// The figure that the modes of a body draw on a disc: where it stays still, where it moves, as sand would show it on a plate that
	// sounds the same pitches. A plate and a skin truly look so; for a string, a pipe or a voice it is their portrait. The brighter the
	// body, the more branches.
	class OrnamentFigure
	{
	public:
		static constexpr double OUTER = 0.93; // of its radius: the rim

		OrnamentFigure() = default;
		// mouth: share of the radius that it leaves empty. modes: the most it is cut by, few for a small one.
		OrnamentFigure(const std::array<float, PITCHES> &resting, double mouth, std::size_t modes);

		bool empty() const { return field.empty(); }
		int branches() const { return symmetry; }
		// -1 to 1, 0 where nothing moves. radius: 0 to 1, angle in radians.
		float at(double radius, double angle) const;

	private:
		static constexpr int RADII = 176, ANGLES = 128; // of half a branch, the other half is its mirror
		int symmetry = 1;
		std::vector<float> field;
	};
}
