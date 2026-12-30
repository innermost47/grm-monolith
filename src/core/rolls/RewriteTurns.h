// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include "models/dice/TakeRules.hpp"

namespace instrument
{
	// Audio thread. The end of a pass is in song time, so a pickup can open the NEXT bar or loop.
	class RewriteTurns
	{
	public:
		void prepare(unsigned revision, int id, double song, double position, double bar, double end)
		{
			if (revision != generation || (id != pattern && mode != RewriteMode::FirstNote) || (song < last && mode != RewriteMode::FirstNote))
				until = -1.0;
			generation = revision;
			pattern = id;
			last = song;
			origin = song - position;
			length = end;
			measure = bar;
		}

		bool start(double position, double snapped, double loopStart)
		{
			const bool first = !active(last);
			if (mode == RewriteMode::FirstNote)
				until = std::numeric_limits<double>::infinity();
			else if (mode != RewriteMode::Always)
			{
				const bool pickup = snapped >= length - EPSILON && position < length;
				const double at = pickup ? loopStart : snapped;
				const double end = mode == RewriteMode::Loop ? length : std::min(length, (std::floor((at + EPSILON) / measure) + 1.0) * measure);
				until = std::max(until, origin + end + (pickup ? length - loopStart : 0.0));
			}
			return first;
		}

		bool active(double song) const { return mode == RewriteMode::Always || song + EPSILON < until; }
		RewriteMode mode = RewriteMode::Bar;

	private:
		static constexpr double EPSILON = 1e-6;
		unsigned generation = 0;
		int pattern = -1;
		double last = -1.0, until = -1.0, origin = 0.0, length = 0.0, measure = 1.0;
	};
}
