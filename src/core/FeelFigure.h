// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "models/FigureStroke.hpp"

namespace instrument
{
	// The last strokes that were heard, with their place in the song: what an accompanist has in his ear when he comes in.
	class FeelFigure
	{
	public:
		void add(double quarter, float strength)
		{
			if (quarter < 0.0) // the song stands still: it has no place
				return;
			if (count > 0 && last().quarter == quarter)
				return grow(strength);
			next = (next + 1) % KEPT;
			count = std::min(count + 1, KEPT);
			last() = {quarter, strength};
		}
		void grow(float strength)
		{
			if (count > 0)
				last().strength = std::max(last().strength, strength);
		}
		// From the oldest. A jump of the song leaves some of them ahead of it: they are out of the stretch.
		template <class Use>
		void between(double from, double to, Use use) const
		{
			for (int i = count - 1; i >= 0; --i)
				if (const auto &one = strokes[static_cast<std::size_t>((next + KEPT - i) % KEPT)]; one.quarter >= from && one.quarter < to)
					use(one);
		}

	private:
		static constexpr int KEPT = 64;
		FigureStroke &last() { return strokes[static_cast<std::size_t>(next)]; }
		std::array<FigureStroke, KEPT> strokes{};
		int next = 0, count = 0;
	};
}
