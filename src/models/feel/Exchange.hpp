// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// The answer of one accompanist to a phrase that has just stopped dead: the rhythm of that phrase, brought where he will play it, then the
	// time that he leaves. All in the quarters of FeelMirror, that never jump.
	struct Exchange
	{
		struct Stroke
		{
			double quarter = 0.0;
			float force = 0.0f; // 0 to 1
			bool onBeat = false;
		};
		static constexpr int MOST = 64, NOBODY = -1;
		std::array<Stroke, MOST> strokes{};
		int count = 0;
		double end = 0.0, until = 0.0; // of his last stroke; how long he waits
		int track = NOBODY, source = NOBODY; // the first track of whoever answers; who asked
		unsigned stamp = 0;			   // another one for each answer

		bool going() const { return track != NOBODY; }
		void add(const Stroke &one)
		{
			if (count < MOST)
				strokes[static_cast<std::size_t>(count++)] = one;
		}
		const Stroke &first() const { return strokes[0]; }
	};
}
