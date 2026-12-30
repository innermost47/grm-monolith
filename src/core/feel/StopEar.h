// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	// Hears a musician stop dead: his strings muted, his keys left, in the middle of a phrase. A note that dies away is none, nor a silence
	// that his phrase has already had. Neither allocates nor waits; times in seconds.
	class StopEar
	{
	public:
		void reset() { *this = {}; }

		void struck(double at)
		{
			if (count > 0 && at - last() < mirror::SURE)
				return;
			next = (next + 1) % KEPT;
			count = std::min(count + 1, KEPT);
			strokes[static_cast<std::size_t>(next)] = at;
			ended = NEVER;
			told = false;
		}

		// The keys of a hand, with its pedal.
		void hold(double at, bool down)
		{
			if (down)
				ended = NEVER;
			else if (holding && count > 0)
				ended = at - last() <= std::min(mirror::HELD, mirror::BREATH * longest(at)) ? at : NEVER; // held longer than the others, it ends a phrase
			holding = down;
		}

		// The peak of an input, window after window.
		void sound(double at, double peak, double window)
		{
			levels[static_cast<std::size_t>(turn = (turn + 1) % LEVELS)] = 20.0 * std::log10(peak + 1.0e-6);
			const auto most = [&](int from, int to) // windows back
			{
				double top = SILENCE;
				for (int i = from; i < to; ++i)
					top = std::max(top, levels[static_cast<std::size_t>((turn + LEVELS - i) % LEVELS)]);
				return top;
			};
			const int before = std::min(LEVELS - PERIODS, static_cast<int>(std::lround(mirror::MUTED_IN / window)));
			const double now = most(0, PERIODS); // long enough for the lowest string
			if (ended != NEVER && now > floor + 0.5 * mirror::MUTED_DB)
				ended = NEVER; // it sounds again
			if (ended == NEVER && most(before, before + PERIODS) - now >= mirror::MUTED_DB)
			{
				ended = at;
				floor = now;
			}
			floor = std::min(floor, now);
		}

		// True once, when it is clear that he will not go on. phrase: the fewest strokes that he has played.
		bool stops(double now, int phrase = mirror::PHRASE)
		{
			if (told || ended == NEVER || now - ended < mirror::SURE || now - last() < silence(now) || inPhrase(now) < phrase)
				return false;
			return told = true;
		}
		double last() const { return strokes[static_cast<std::size_t>(next)]; }
		bool any() const { return count > 0; }
		bool stopped() const { return told; }

	private:
		static constexpr int KEPT = 32, LEVELS = 24, PERIODS = 3;
		static constexpr double NEVER = -1.0, SILENCE = -120.0;
		template <class Use>
		void lately(double now, Use use) const
		{
			for (int i = count - 1; i >= 0; --i)
				if (const double at = strokes[static_cast<std::size_t>((next + KEPT - i) % KEPT)]; now - at < mirror::PHRASE_SECONDS)
					use(at);
		}
		int inPhrase(double now) const
		{
			int found = 0;
			lately(now, [&found](double) { ++found; });
			return found;
		}
		// From one stroke to the next, in his phrase.
		double longest(double now) const
		{
			double before = NEVER, most = 0.0;
			lately(now, [&](double at)
			{
				if (before >= 0.0)
					most = std::max(most, at - before);
				before = at;
			});
			return most;
		}
		// Longer than any that his phrase has had.
		double silence(double now) const { return std::clamp(mirror::BREATH * longest(now), mirror::LEAST_SILENCE, mirror::MOST_SILENCE); }

		std::array<double, KEPT> strokes{};
		std::array<double, LEVELS> levels = [] { std::array<double, LEVELS> all{}; all.fill(SILENCE); return all; }();
		int next = 0, count = 0, turn = 0;
		double ended = NEVER, floor = 0.0;
		bool holding = false, told = false;
	};
}
