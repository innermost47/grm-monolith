// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// A stroke that Feel may play and that nobody wrote.
	struct LiveStroke
	{
		double at = 0.0, until = 0.0; // steps, from the start of the plan
		int module = 0, key = 0;
		float velocity = 0.0f;
		double rank = 0.0;	// see GrooveStroke
		bool heard = false; // the last time it was reached
		float share = 1.0f; // of that velocity: how light a hand gives it
		int roll = 0;		// see GrooveStroke
		bool start = false;
		double landing = 0.0; // where on its head, 0 to 1
		bool doubles = false; // the written rhythm, twice as fast: whatever the energy

		float force() const { return velocity * share; }
	};

	// All of them, by time. On the audio thread: nothing is allocated.
	struct LivePlan
	{
		std::array<LiveStroke, 2 * SEQ_CAPACITY> strokes{};
		int count = 0;

		void add(const LiveStroke &one)
		{
			if (count < static_cast<int>(strokes.size()))
				strokes[static_cast<std::size_t>(count++)] = one;
		}
		LiveStroke &operator[](int i) { return strokes[static_cast<std::size_t>(i)]; }
		auto begin() { return strokes.begin(); }
		auto end() { return strokes.begin() + count; }
		auto begin() const { return strokes.begin(); }
		auto end() const { return strokes.begin() + count; }
	};
}
