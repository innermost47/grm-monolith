// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/FingerSlide.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	namespace
	{
		double eased(double x) { return x * x * (3.0 - 2.0 * x); }

		// Of the way from a closed hole to an open one, in pitch, for that share of it uncovered: the air of the hole and that of the pipe
		// under it carry the wave side by side.
		double uncovered(double share) { return share * (1.0 + flutes::HOLE_PULL) / (1.0 + flutes::HOLE_PULL * share); }
	}

	void FingerSlide::start(double from, double to, double struck, double next, double seconds)
	{
		origin = at = from;
		target = to;
		before = strength = struck;
		after = next;
		elapsed = 0.0;
		lasts = std::max(seconds, 1e-6);
		holes = std::max(1, static_cast<int>(std::ceil(std::abs(SEMITONES_PER_OCTAVE * std::log2(to / from)) / flutes::HOLE_SEMITONES - 1e-6)));
		moving = true;
	}

	void FingerSlide::retune(double ratio)
	{
		origin *= ratio;
		target *= ratio;
		at *= ratio;
	}

	void FingerSlide::advance(double seconds)
	{
		if (!moving)
			return;
		elapsed += seconds;
		if (elapsed >= lasts)
		{
			at = target;
			strength = after;
			moving = false;
			return;
		}
		// Each finger starts while the one before it is half way.
		const double step = lasts / (holes + 1);
		double gone = 0.0;
		for (int hole = 0; hole < holes; ++hole)
		{
			const double moved = eased(std::clamp((elapsed - hole * step) / (2.0 * step), 0.0, 1.0));
			gone += target > origin ? uncovered(moved) : 1.0 - uncovered(1.0 - moved);
		}
		at = origin * std::pow(target / origin, gone / holes);
		strength = before + (after - before) * eased(elapsed / lasts);
	}
}
