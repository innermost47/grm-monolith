// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "models/light/SoundLight.hpp"
#include "models/bodies/StrongMode.hpp"

namespace instrument::light
{
	// The figure that the modes of a body draw in one petal, alive: each mode that sounds swings, slowly enough for the eye, so that the
	// figure of a held chord never stops moving and that of a silent body stands still.
	class PetalFigure
	{
	public:
		static constexpr int HEIGHTS = 64, SIDES = 36; // from its foot to beyond its tip, from the axis to the edge
		static constexpr float LOWEST = -0.15f, HIGHEST = 1.12f; // what the field covers, in heights of a petal: 0 its foot, 1 the furthest it goes
		static float rowOf(float height) { return (height - LOWEST) / (HIGHEST - LOWEST) * (HEIGHTS - 1); }
		using Field = std::array<float, HEIGHTS * SIDES>;

		PetalFigure();													// of a sound that has no body
		explicit PetalFigure(const std::array<float, PITCHES> &resting); // the same if that body is not solved yet

		// False when nothing moved.
		bool sound(const std::array<float, PITCHES> &level, double elapsedSeconds);
		bool sound(float level, double elapsedSeconds); // the same of all its modes
		const Field &field() const { return moves; }	// about -1 to 1, 0 where nothing moves
		const Field &resting() const { return still; }

	private:
		struct Swing
		{
			Field shape;
			double pace, phase;
			float level;
			int pitch;
		};
		explicit PetalFigure(const std::vector<StrongMode> &modes);
		void draw();
		template <typename Level> bool advance(Level level, double elapsedSeconds);

		std::vector<Swing> swings;
		Field still{}, moves{};
	};
}
