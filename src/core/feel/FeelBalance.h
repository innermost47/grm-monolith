// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/FeelSource.h"

namespace instrument
{
	// How loud each module sounds, and the effort that lays its strokes just over a drone. It listens to what every stroke gives,
	// so that a deep drum and a small one both find their own effort. It never touches the sound.
	class FeelBalance
	{
	public:
		void prepare(double sampleRate)
		{
			window = std::max(1, static_cast<int>(std::lround(sampleRate * WINDOW)));
			reset();
		}
		void reset()
		{
			count = 0;
			drone = 0.0;
			tracks.fill({});
		}

		void align() // the windows start with the song
		{
			count = 0;
			for (auto &track : tracks)
				track.sum = 0.0;
		}

		void collect(int m, double left, double right) { tracks[m].sum += left * left + right * right; }

		// After every module was collected. droning: the modules that hold a drone, one bit each. True once per window.
		bool turn(unsigned droning)
		{
			if (++count < window)
				return false;
			double held = 0.0;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				auto &track = tracks[m];
				track.power = std::exchange(track.sum, 0.0) / window;
				if ((droning >> m & 1u) != 0)
					held += track.power;
				listen(track);
			}
			count = 0;
			// A drone is itself plucked: only its long level counts.
			drone += (held - drone) * WINDOW / (held > drone ? SETTLING : 4.0 * SETTLING);
			for (auto &track : tracks)
				track.rest += (restOf(track) - track.rest) * WINDOW / SETTLING;
			return true;
		}

		void struck(int m, double written, double effort)
		{
			auto &track = tracks[m];
			track.usual = track.usual == 0.0 ? written : track.usual + (written - track.usual) / HABIT;
			if (track.waiting > 0)
				return;
			track.waiting = RISE;
			track.effort = std::max(0.01, effort);
			track.ground = track.power;
			track.best = 0.0;
		}

		double rest(int m) const { return tracks[m].rest; } // in odds of effort, 0 as written

	private:
		static constexpr double WINDOW = 0.05, SETTLING = 1.0, HABIT = 16.0, SURE = 8.0;
		static constexpr int RISE = 3; // windows a stroke takes to give all it has
		struct Track
		{
			double sum = 0.0, power = 0.0;
			double effort = 0.0, ground = 0.0, best = 0.0, usual = 0.0;
			double gain = 0.0, known = 0.0; // dB that a full stroke gives
			double rest = 0.0;
			int waiting = 0;
		};
		static double decibels(double power) { return 10.0 * std::log10(power + 1.0e-12); }

		void listen(Track &track)
		{
			if (track.waiting == 0)
				return;
			track.best = std::max(track.best, track.power);
			if (--track.waiting > 0 || track.best < 2.0 * track.ground)
				return; // lost in what already rang
			const double given = decibels(track.best - track.ground) - 20.0 * std::log10(track.effort);
			track.known = std::min(track.known + 1.0, SURE);
			track.gain += (given - track.gain) / track.known;
		}

		double restOf(const Track &track) const
		{
			const double level = decibels(drone);
			if (track.known == 0.0 || level < feel::DRONE_LEAST)
				return 0.0;
			const double effort = std::pow(10.0, (level + feel::DRONE_ABOVE - track.gain) / 20.0);
			// A drone louder than the score does not push it up: the musician must not calm the others by coming in.
			return std::clamp(FeelSource::odds(effort) - FeelSource::odds(track.usual), -feel::LIFT, 0.0);
		}

		std::array<Track, NUM_MODULES> tracks{};
		double drone = 0.0;
		int count = 0, window = 1;
	};
}
