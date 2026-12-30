// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomSwitchTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include "core/room/RoomDSP.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool RoomSwitchTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr double SIZE = 8.0, ABSORPTION = 0.2, TONE = 200.0;
		auto room = std::make_unique<RoomDSP>();
		auto on = SolvedRoom::make(SIZE, ABSORPTION), off = on;
		off.heard = false;
		const double direct = on.direct_gain[0];
		room->prepare(DEFAULT_SAMPLE_RATE);
		room->applyConfig(on);

		int sample = 0;
		double last = 0.0;
		// Plays the tone (or silence) and returns the largest step and the largest distance from the dry sound.
		const auto play = [&](double seconds, double level, double &step, double &fromDry, double &peak)
		{
			step = fromDry = peak = 0.0;
			for (int i = 0; i < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE); ++i, ++sample)
			{
				const double x = level * std::sin(2.0 * PI * TONE * sample / DEFAULT_SAMPLE_RATE);
				double l, r;
				room->process(SolvedRoom::firstModule(x, x), l, r);
				step = std::max(step, std::abs(l - last));
				fromDry = std::max(fromDry, std::abs(l - direct * x));
				peak = std::max(peak, std::abs(l));
				last = l;
			}
		};
		double steady, step, fromDry, peak;
		play(0.5, 1.0, steady, fromDry, peak);
		check(fromDry > 0.1, "the room is heard");

		room->applyConfig(off);
		play(2.0 * ROOM_SWITCH_SECONDS, 1.0, step, fromDry, peak);
		check(step < 1.5 * steady, "it leaves without a click");
		play(0.1, 1.0, step, fromDry, peak);
		check(fromDry == 0.0, "then the modules leave exactly dry, at the level of their direct sound");
		play(6.0, 0.0, step, fromDry, peak);
		check(peak == 0.0, "no tail is left behind");

		room->applyConfig(on);
		play(0.5, 0.0, step, fromDry, peak);
		check(peak < 1e-4, "the room comes back empty");
		play(0.5, 1.0, step, fromDry, peak);
		check(fromDry > 0.1 && std::isfinite(peak), "and answers again");

		// A separate output leaves its module as it is, whatever its distance.
		auto stem = std::make_unique<RoomDSP>();
		stem->prepare(DEFAULT_SAMPLE_RATE);
		stem->applyConfig(on, false);
		double l = std::numeric_limits<double>::quiet_NaN(), r = l;
		const auto in = SolvedRoom::firstModule(1.0, 1.0);
		stem->process(in, l, r);
		check(std::isfinite(l) && std::isfinite(r), "a sleeping room writes both dry outputs without reading their old contents");
		check(l == in.left[0] && direct != 1.0, "a dry separate output keeps its own level");
		return ok;
	}
}
