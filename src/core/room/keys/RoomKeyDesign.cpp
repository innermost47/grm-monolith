// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/keys/RoomKeyDesign.h"
#include <algorithm>
#include <cmath>
#include "core/room/DirectPathDesign.h"
#include "core/room/EarlyReflectionDesign.h"
#include "core/room/RoomLossDesign.h"

namespace instrument
{
	namespace
	{
		constexpr double FIRST_EDGE = MIDI_NOTE_MIN - 0.5; // of the first key

		// Through every point, smoothly, never beyond the highest nor the lowest of two neighbours (Fritsch and Butland 1984);
		// the last one goes on to the first. `at`: in points.
		double through(const double (&points)[RoomKeyShape::POINTS], double at)
		{
			constexpr int COUNT = RoomKeyShape::POINTS;
			const double whole = std::floor(at), t = at - whole;
			const int first = static_cast<int>(whole);
			const auto point = [&](int i) { return points[((i % COUNT) + COUNT) % COUNT]; };
			const auto slope = [&point](int i)
			{
				const double before = point(i) - point(i - 1), after = point(i + 1) - point(i);
				return before * after > 0.0 ? 2.0 * before * after / (before + after) : 0.0;
			};
			const double from = point(first), to = point(first + 1), square = t * t, cube = square * t;
			const double rise = 3.0 * square - 2.0 * cube;
			return from + rise * (to - from) + (cube - 2.0 * square + t) * slope(first) + (cube - square) * slope(first + 1);
		}
	}

	double RoomKeyDesign::keyOf(int point, const RoomKeyShape &shape)
	{
		return FIRST_EDGE + shape.period * ((point + 0.5) / RoomKeyShape::POINTS + shape.phaseDegrees / (2.0 * ROOM_KEY_HALF_TURN));
	}

	double RoomKeyDesign::metres(const RoomGeometry &geometry, double pan, double position)
	{
		const double far = DirectPathDesign::distance(geometry, ROOM_SOURCE_DISTANCE_MAX, pan), nearest = std::min(ROOM_SOURCE_DISTANCE_DEFAULT, far);
		return nearest * std::pow(far / nearest, position);
	}

	double RoomKeyDesign::proximity(int module, double note, const RoomKeyShape &shape)
	{
		const int curve = shape.curve;
		if (curve == RoomKeyAlways)
			return 1.0;
		if (curve == RoomKeyLowNear || curve == RoomKeyHighNear)
		{
			const double height = std::clamp((note - MIDI_NOTE_MIN) / (MIDI_NOTE_MAX - MIDI_NOTE_MIN), 0.0, 1.0);
			return curve == RoomKeyHighNear ? height : 1.0 - height;
		}
		// A curve that comes back is that of the whole keyboard, read faster.
		const double along = (note - FIRST_EDGE) * ROOM_KEY_PERIOD / shape.period - shape.phaseDegrees * ROOM_KEY_PERIOD / (2.0 * ROOM_KEY_HALF_TURN);
		if (curve == RoomKeyDrawn)
			return 1.0 - through(shape.points, along * RoomKeyShape::POINTS / ROOM_KEY_PERIOD - 0.5);
		const double width = curve == RoomKeyNarrow ? 0.5 : curve == RoomKeyWide ? 2.0 : 1.0;
		// The shortest signed offset keeps a peak continuous across the last and first MIDI keys.
		const double x = std::remainder(along - (module + 0.5) * ROOM_KEY_SPAN, ROOM_KEY_PERIOD) / (0.5 * width * ROOM_KEY_SPAN);
		const double square = x * x;
		return std::exp2(-square * (ROOM_KEY_CURVATURE + (1.0 - ROOM_KEY_CURVATURE) * square));
	}

	void RoomKeyDesign::design(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomKeyMap &map)
	{
		auto placed = stands;
		placed.count = NUM_MODULES;
		for (int m = 0; m < NUM_MODULES; ++m)
			map.reference[m] = stands.at[static_cast<std::size_t>(m)].distance;
		RoomConfig scratch;
		for (int k = 0; k <= ROOM_KEY_INTERVALS; ++k)
		{
			const double fraction = static_cast<double>(k) / ROOM_KEY_INTERVALS;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				auto &stand = placed.at[static_cast<std::size_t>(m)];
				const double distance = metres(geometry, stand.pan, fraction);
				stand.distance = distance;
				auto &path = map.paths[m][k];
				path.length = distance / SPEED_OF_SOUND * sampleRate;
				RoomLossDesign::designAirTap(distance, sampleRate, path.gain, path.pole);
				path.gain /= distance;
			}
			EarlyReflectionDesign::designImages(geometry, placed, sampleRate, scratch);
			for (int m = 0; m < NUM_MODULES; ++m)
				std::copy_n(scratch.images[m], ROOM_IMAGE_SOURCES, map.paths[m][k].images);
		}
	}

	void RoomKeyDesign::interpolate(const RoomKeyMap &map, int module, double position, RoomKeyPath &out)
	{
		const double index = std::clamp(position, 0.0, 1.0) * ROOM_KEY_INTERVALS;
		const int k = std::min(static_cast<int>(index), ROOM_KEY_INTERVALS - 1);
		blend(map.paths[module][k], map.paths[module][k + 1], index - k, out);
	}

	void RoomKeyDesign::blend(const RoomKeyPath &a, const RoomKeyPath &b, double fraction, RoomKeyPath &out)
	{
		const auto mix = [fraction](double x, double y) { return x + fraction * (y - x); };
		out.length = mix(a.length, b.length);
		out.gain = mix(a.gain, b.gain);
		out.pole = mix(a.pole, b.pole);
		for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
		{
			const auto &x = a.images[i], &y = b.images[i];
			auto &tap = out.images[i];
			tap.length = mix(x.length, y.length);
			tap.gainLeft = mix(x.gainLeft, y.gainLeft);
			tap.gainRight = mix(x.gainRight, y.gainRight);
			tap.airPole = mix(x.airPole, y.airPole);
			tap.reflection = x.reflection;
		}
	}
}
