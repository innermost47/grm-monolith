// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Drums.h"
#include <algorithm>
#include "core/DrumConstants.hpp"

namespace instrument
{
	const DrumStroke &Drums::strokeAt(int drum, int semitone)
	{
		const int index = (semitone % drums::STROKES + drums::STROKES) % drums::STROKES;
		return drums::STROKE_TABLE[std::clamp(drum, 0, DrumCount - 1)][index];
	}

	bool Drums::playsStrokes(const BodyModuleParams &p)
	{
		return p.geom == GEOM_MEMBRANE && p.drum != DrumFree && !p.keytrack;
	}

	bool Drums::answers(const BodyModuleParams &p, int key)
	{
		return !playsStrokes(p) || strokeAt(p.drum, key).plays();
	}

	DrumStroke Drums::stroke(const BodyModuleParams &p, int key)
	{
		if (playsStrokes(p))
			return strokeAt(p.drum, key);
		if (p.geom == GEOM_MEMBRANE && p.drum > DrumZones)
			return strokeAt(p.drum, drums::OPEN_STROKE[p.drum]);
		return {};
	}
}
