// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/modules/ParameterRegistry.h"
#include "core/room/RoomGeometry.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "models/room/RoomStands.hpp"
#include "models/room/RoomKeyMap.hpp"
#include "models/room/RoomKeySetting.hpp"

namespace instrument
{
	class RoomKeyDesign
	{
	public:
		// 1 where the module is nearest, 0 where it is farthest.
		static double proximity(int module, double note, const RoomKeyShape &shape = {});
		static double position(int module, double note, double depth, const RoomKeyShape &shape)
		{
			return depth * (1.0 - proximity(module, note, shape));
		}
		// The key over which a point of a drawn curve stands. Those of the other repeats are whole periods away.
		static double keyOf(int point, const RoomKeyShape &shape);
		// The distance in the room of a position between the nearest (0) and the wall (1), in the direction of a pan.
		static double metres(const RoomGeometry &geometry, double pan, double position);
		static void design(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomKeyMap &map);
		static void interpolate(const RoomKeyMap &map, int module, double position, RoomKeyPath &out);
		static void blend(const RoomKeyPath &a, const RoomKeyPath &b, double fraction, RoomKeyPath &out);

		// What the knobs of a module say. `read`: the value of a parameter, by its id.
		template <class Read>
		static RoomKeySetting setting(int module, Read &&read)
		{
			const auto prefix = ParameterRegistry::modulePrefix(module);
			const auto choice = [&](const char *id) { return static_cast<int>(read(prefix + id) + 0.5f); };
			RoomKeySetting setting;
			setting.curve = choice(roomkeys::CURVE_ID);
			setting.phase = read(prefix + roomkeys::PHASE_ID);
			setting.repeats = choice(roomkeys::REPEATS_ID);
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				setting.points[static_cast<std::size_t>(k)] = read(prefix + roomkeys::pointId(k));
			return setting;
		}
		// The shape of a module, the phase of the room with its own.
		template <class Read>
		static RoomKeyShape shape(int module, Read &&read) { return setting(module, read).shape(read(std::string(ROOM_KEY_PHASE_ID))); }
	};
}
