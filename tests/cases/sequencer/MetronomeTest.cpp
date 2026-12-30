// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/MetronomeTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/sequencer/Metronome.h"
#include "models/sequencer/SongPlace.hpp"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		constexpr double RATE = 48000.0, BPM = 120.0;
		std::vector<float> render(int block, SequencerGrid grid, bool on)
		{
			Metronome metronome;
			metronome.prepare(RATE);
			std::vector<float> out(static_cast<std::size_t>(3.0 * RATE), 0.0f);
			const int total = static_cast<int>(out.size());
			for (int at = 0; at < total; at += block)
			{
				OutputBuses buses;
				buses.mainLeft = out.data() + at;
				metronome.render(buses, {true, at * BPM / (60.0 * RATE), BPM, grid}, std::min(block, total - at), on);
			}
			return out;
		}
		std::vector<int> onsets(const std::vector<float> &x)
		{
			std::vector<int> starts;
			int quiet = 1 << 20;
			for (int i = 0; i < static_cast<int>(x.size()); ++i)
			{
				const bool sounds = std::abs(x[static_cast<std::size_t>(i)]) > 1e-4f;
				if (sounds && quiet > 2000)
					starts.push_back(i);
				quiet = sounds ? 0 : quiet + 1;
			}
			return starts;
		}
	}

	bool MetronomeTest::run()
	{
		const SequencerGrid three{SequencerGrid::signature(3, 4), false}, six{SequencerGrid::signature(6, 8), false};
		const auto plain = render(512, three, true), other = render(333, three, true), quick = render(512, six, true);
		const auto beats = onsets(plain), eighths = onsets(quick);
		bool ok = plain == other && beats.size() == 6 && eighths.size() == 12;
		for (std::size_t i = 1; i < beats.size(); ++i)
			ok &= std::abs(beats[i] - beats[0] - static_cast<int>(i) * 24000) < 40;
		const float peak = *std::max_element(plain.begin(), plain.end(), [](float a, float b) { return std::abs(a) < std::abs(b); });
		const auto part = [&plain](int from) { return std::vector<float>(plain.begin() + from, plain.begin() + from + 4000); };
		const bool accents = part(0) != part(24000) && part(24000) == part(48000) && part(0) == part(72000);
		const auto silent = render(512, three, false);
		const bool off = std::all_of(silent.begin(), silent.end(), [](float x) { return x == 0.0f; });
		std::printf("  %zu beats, %zu eighths, peak %.3f, accents %d, off %d\n", beats.size(), eighths.size(), static_cast<double>(peak), accents, off);
		ok &= std::abs(std::abs(peak) - Metronome::LEVEL) < 0.01f && accents && off;

		const auto place = SongPlace::at({true, 7.5, BPM, three});
		const auto launched = SongPlace::at({true, 9.0, BPM, three, 6.0});
		const auto eighth = SongPlace::at({true, 3.5, BPM, six});
		const bool counted = place.bar == 2 && place.beat == 1 && launched.bar == 3 && launched.beat == 0 && eighth.bar == 1 && eighth.beat == 1 &&
							 SongPlace::at({}).packed() == -1 && SongPlace::unpacked(place.packed()).bar == 2;
		std::printf("  bars and beats counted: %d\n", counted);
		return ok && counted;
	}
}
