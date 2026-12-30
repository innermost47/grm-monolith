// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/keys/RoomKeyLayouts.h"
#include <algorithm>
#include "core/room/keys/RoomKeyDesign.h"

namespace instrument
{
	namespace
	{
		using Modules = std::array<RoomKeySetting, NUM_MODULES>;
		constexpr double SPLIT = 60.0, BLUR = 8.0; // keys: middle C, and how far on both sides of it the hands meet
		constexpr int ONCE = 0, THREE_TIMES = 2;   // of roomkeys::TIMES

		RoomKeySetting ready(RoomKeyCurve curve, double phase = 0.0, int repeats = ONCE)
		{
			RoomKeySetting setting;
			setting.curve = curve;
			setting.phase = phase;
			setting.repeats = repeats;
			return setting;
		}

		Modules four(RoomKeyCurve curve, int repeats = ONCE)
		{
			Modules modules;
			modules.fill(ready(curve, 0.0, repeats));
			return modules;
		}

		// 0 up to `from`, 1 past `to`, smooth in between.
		double rise(double from, double to, double key)
		{
			const double t = std::clamp((key - from) / (to - from), 0.0, 1.0);
			return t * t * (3.0 - 2.0 * t);
		}

		// A drawn curve that goes through `far` (0 near, 1 far) at each of its points.
		template <class Far>
		RoomKeySetting drawn(Far far)
		{
			auto setting = ready(RoomKeyDrawn);
			const auto shape = setting.shape(0.0);
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				setting.points[static_cast<std::size_t>(k)] = far(RoomKeyDesign::keyOf(k, shape));
			return setting;
		}

		// Takes the zone of a module to a key of the piano.
		RoomKeySetting zoneAt(int module, double key)
		{
			const double own = (module + 0.5) * ROOM_KEY_SPAN - 0.5;
			return ready(RoomKeyZone, (key - own) * 2.0 * ROOM_KEY_HALF_TURN / ROOM_KEY_PERIOD);
		}

		std::vector<RoomKeyLayout> make()
		{
			constexpr const char *ZONES = "A zone each", *HANDS = "Low and high", *ROUND = "Again and again", *TOGETHER = "All together";
			const auto left = drawn([](double key) { return rise(SPLIT - BLUR, SPLIT + BLUR, key); });
			const auto right = drawn([](double key) { return 1.0 - rise(SPLIT - BLUR, SPLIT + BLUR, key); });
			const auto low = ready(RoomKeyLowNear), high = ready(RoomKeyHighNear);
			Modules middle, ends;
			middle.fill(drawn([](double key) { return rise(10.0, 36.0, std::abs(key - SPLIT)); }));
			ends.fill(drawn([](double key) { return 1.0 - rise(8.0, 34.0, std::abs(key - SPLIT)); }));
			return {
				{"Four zones", "Zones", ZONES, four(RoomKeyZone)},
				{"Four wide zones", "Wide zones", ZONES, four(RoomKeyWide)},
				{"Four narrow zones", "Narrow zones", ZONES, four(RoomKeyNarrow)},
				{"Alpha stays, the others pass", "Alpha stays", ZONES, {ready(RoomKeyAlways), zoneAt(1, 36.0), zoneAt(2, 64.0), zoneAt(3, 92.0)}},
				{"Two hands, two modules each", "Two hands", HANDS, {left, left, right, right}},
				{"Two against two, all along", "Low, high", HANDS, {low, high, low, high}},
				{"Three turns of the four", "3 turns", ROUND, four(RoomKeyZone, THREE_TIMES)},
				{"Round the notes of an octave", "Octave", ROUND, four(RoomKeyZone, roomkeys::EVERY_OCTAVE)},
				{"Near in the middle", "Middle", TOGETHER, middle},
				{"Near at both ends", "Ends", TOGETHER, ends},
				{"Always near", "All near", TOGETHER, four(RoomKeyAlways)},
			};
		}
	}

	const std::vector<RoomKeyLayout> &RoomKeyLayouts::all()
	{
		static const auto layouts = make();
		return layouts;
	}
}
