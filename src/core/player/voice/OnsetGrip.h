// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <utility>

namespace instrument
{
	// The muscles that bring the folds together work hardest just before a voice begins, then let go a little once it runs (Hirose & Gay,
	// Phonetica 25, 1972). So does whoever feels their voice about to fail: on a soft note right under the first resonance of the mouth, folds that
	// stay as far apart as in the middle of a breathy note never beat again after a consonant. How fast: estimates.
	class OnsetGrip
	{
	public:
		void reset() { top = bottom = 0.0; fresh = true; }
		// What is left of the gap a singer asks for, `firm` to 1. `x`: where the lower edges are; `length`: of the folds (m).
		double hold(double firm, double x, double length, double dt)
		{
			if (std::exchange(fresh, false))
				apart = firm;
			top = std::max(x, top - dt / MEMORY * (top - x));
			bottom = std::min(x, bottom + dt / MEMORY * (x - bottom));
			const double wanted = firm + (1.0 - firm) * std::min(1.0, (top - bottom) / (BEATING * length));
			apart += dt / (wanted < apart ? GRIPS : LETS_GO) * (wanted - apart);
			return apart;
		}
		double now() const { return apart; }

	private:
		static constexpr double BEATING = 0.02; // of the length, how far folds swing once the voice runs for good: less, and a soft note comes and goes (estimate)
		static constexpr double MEMORY = 0.03, GRIPS = 0.02, LETS_GO = 1.0; // s
		double top = 0.0, bottom = 0.0, apart = 1.0;
		bool fresh = true;
	};
}
