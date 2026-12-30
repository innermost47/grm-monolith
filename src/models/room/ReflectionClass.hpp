// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomSurface.hpp"

namespace instrument
{
	// The surfaces an early reflection has met: every reflection of one class loses the same per band (the four
	// walls share one material), so the room filters each class once, whatever the image or the module. The single
	// reflections come first, REFLECTION_WALL_WALL being the first double one.
	enum ReflectionClass
	{
		REFLECTION_WALL,
		REFLECTION_FLOOR,
		REFLECTION_CEILING,
		REFLECTION_WALL_WALL,
		REFLECTION_WALL_FLOOR,
		REFLECTION_WALL_CEILING,
		REFLECTION_FLOOR_CEILING,
		REFLECTION_CLASS_COUNT
	};

	// A class's surfaces: the one its filter ends with, and the one before it (ROOM_SURFACE_COUNT for a single
	// reflection). A reflection loses what each surface takes, one after the other.
	struct ReflectionSurfaces
	{
		RoomSurface last;
		RoomSurface before;
	};
	constexpr ReflectionSurfaces REFLECTION_SURFACES[REFLECTION_CLASS_COUNT] = {
		{ROOM_SURFACE_WALLS, ROOM_SURFACE_COUNT},	  // REFLECTION_WALL
		{ROOM_SURFACE_FLOOR, ROOM_SURFACE_COUNT},	  // REFLECTION_FLOOR
		{ROOM_SURFACE_CEILING, ROOM_SURFACE_COUNT},	  // REFLECTION_CEILING
		{ROOM_SURFACE_WALLS, ROOM_SURFACE_WALLS},	  // REFLECTION_WALL_WALL
		{ROOM_SURFACE_WALLS, ROOM_SURFACE_FLOOR},	  // REFLECTION_WALL_FLOOR
		{ROOM_SURFACE_WALLS, ROOM_SURFACE_CEILING}, // REFLECTION_WALL_CEILING
		{ROOM_SURFACE_FLOOR, ROOM_SURFACE_CEILING}, // REFLECTION_FLOOR_CEILING
	};
}
