// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	// Tells whether what the accompanists play comes back through a microphone: nearly each of their strokes is heard again, always as long
	// after. A musician who plays with them is neither so faithful nor so regular. Neither allocates nor waits; times in seconds.
	class EchoEar
	{
	public:
		void reset() { *this = {}; }

		void played(double at)
		{
			auto &slot = sent[static_cast<std::size_t>(next = (next + 1) % KEPT)];
			settle(slot);
			slot = {at, false};
		}
		// A stroke of the input; true when it is taken for one of theirs.
		bool heard(double at)
		{
			Sent *found = nullptr;
			double delay = 0.0;
			for (auto &one : sent)
			{
				if (one.at >= 0.0 && at - one.at > mirror::ECHO)
					settle(one);
				const double after = at - one.at;
				if (one.at >= 0.0 && !one.back && after >= 0.0 && (found == nullptr || std::abs(after - usual) < std::abs(delay - usual)))
				{
					found = &one;
					delay = after;
				}
			}
			if (found == nullptr)
				return false;
			const bool theirs = echoes() && std::abs(delay - usual) < 2.0 * spread + mirror::MARGIN;
			found->back = true;
			const double news = 1.0 / std::min(++known, HABIT);
			spread += news * (std::abs(delay - usual) - spread);
			usual += news * (delay - usual);
			return theirs;
		}
		bool echoes() const { return judged >= mirror::ECHOES && share > mirror::MOST && spread < mirror::STEADY; }

	private:
		struct Sent
		{
			double at = -1.0;
			bool back = false;
		};
		void settle(Sent &one) // its time is over
		{
			if (one.at < 0.0)
				return;
			share += ((one.back ? 1.0 : 0.0) - share) / std::min(++judged, HABIT);
			one.at = -1.0;
		}
		static constexpr int KEPT = 16, HABIT = 16;
		std::array<Sent, KEPT> sent{};
		int next = 0, known = 0, judged = 0;
		double usual = 0.0, spread = 0.0, share = 0.0;
	};
}
