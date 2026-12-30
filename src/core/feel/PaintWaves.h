// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/Serpent.h"

namespace instrument
{
	// What makes the lines painted with Animate move: a serpent for each track, fed by the strokes that reach it. It has a clock of its own and
	// lives as soon as the song plays, whether anybody follows or not: Feel decides how firm a stroke is, this one where its pitch goes. Nothing
	// here ever reaches the energy.
	class PaintWaves
	{
	public:
		using Reach = std::array<double, SEQ_TRACKS>; // how much of a stroke arrives at each serpent, 0 nothing
		PaintWaves() { reset(); }

		void reset()
		{
			phase = 0.0;
			for (auto &one : serpents)
				one.reset();
		}

		void feed(const Reach &reach, double force)
		{
			for (std::size_t t = 0; t < serpents.size(); ++t)
				if (const double here = force * reach[t]; here > 0.0)
					serpents[t].feed(here);
		}

		// One sample. beats: per second, 0 once the song has stopped: they lie down.
		void advance(double sampleRate, double beats)
		{
			phase += serpent::RATE;
			if (phase < sampleRate)
				return;
			phase -= sampleRate;
			const bool plays = beats > 0.0;
			for (auto &one : serpents)
				one.step((plays ? beats : AT_REST) / serpent::RATE, plays ? serpent::CALM : serpent::LIES_DOWN);
		}

		// Semitones, at a share of the free part of a line. Any thread.
		double motion(int track, double share) const { return serpents[static_cast<std::size_t>(track)].motion(share); }
		bool stirs(int track) const { return serpents[static_cast<std::size_t>(track)].stirs(); }

	private:
		static constexpr double AT_REST = 2.0; // beats per second without a song
		double phase = 0.0;
		std::array<Serpent, SEQ_TRACKS> serpents;
	};
}
