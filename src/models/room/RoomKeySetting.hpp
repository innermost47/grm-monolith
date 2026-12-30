// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "core/room/keys/RoomKeyConstants.hpp"
#include "models/room/RoomKeyShape.hpp"

namespace instrument
{
	// The curve of one module along the keyboard, as its knobs give it.
	struct RoomKeySetting
	{
		static constexpr double SAME_PHASE = 0.05, SAME_POINT = 0.0005; // less than a knob tells

		int curve = RoomKeyZone;
		double phase = 0.0;								   // degrees, on top of the room's
		int repeats = 0;								   // one of roomkeys::REPEATS
		std::array<double, RoomKeyShape::POINTS> points{}; // of a drawn curve: 0 near, 1 far

		RoomKeyShape shape(double roomPhase) const
		{
			RoomKeyShape found;
			found.curve = curve;
			found.phaseDegrees = roomPhase + phase;
			found.period = roomkeys::period(repeats);
			std::copy(points.begin(), points.end(), found.points);
			return found;
		}

		// What its curve does not use does not count.
		bool sameAs(const RoomKeySetting &other) const
		{
			if (curve != other.curve || (RoomKeyShape::turns(curve) && (repeats != other.repeats || std::abs(phase - other.phase) > SAME_PHASE)))
				return false;
			for (std::size_t k = 0; curve == RoomKeyDrawn && k < points.size(); ++k)
				if (std::abs(points[k] - other.points[k]) > SAME_POINT)
					return false;
			return true;
		}
	};
}
