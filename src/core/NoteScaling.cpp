// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/NoteScaling.h"
#include <algorithm>
#include <cmath>
#include "core/Tuning.h"

namespace instrument
{
	BodyModuleParams NoteScaling::apply(const BodyModuleParams &params, const NoteMap &map, double frequency)
	{
		if (!map.active || !(frequency > 0.0))
			return params;

		// Beyond the map's ends the body keeps the last solved shape; the note itself stays exact.
		const double position = std::clamp(Tuning::noteOf(frequency) - NOTE_MAP_LOWEST_NOTE, 0.0, NOTE_MAP_SIZE - 1.0);
		const int lower = std::min(static_cast<int>(position), NOTE_MAP_SIZE - 2);
		const double t = position - lower;
		const BodyScale &a = map.notes[lower];
		const BodyScale &b = map.notes[lower + 1];

		BodyModuleParams q = params;
		q.size *= std::exp(a.logSize + t * (b.logSize - a.logSize));
		q.thickness *= std::exp(a.logThickness + t * (b.logThickness - a.logThickness));
		q.tension *= std::exp(a.logTension + t * (b.logTension - a.logTension));
		return q;
	}
}
