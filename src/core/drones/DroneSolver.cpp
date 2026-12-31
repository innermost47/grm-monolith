// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drones/DroneSolver.h"
#include <cmath>
#include "core/drones/DroneConstants.hpp"

namespace instrument
{
	DronePlay DroneSolver::read(const Settings &s, const std::string &module)
	{
		const auto pitch = [&](const std::string &id) { return static_cast<int>(std::lround(s.get(module + id, 0.0f))) - 1; };
		DronePlay play;
		play.on = s.get(module + drones::ON_ID, 0.0f) >= 0.5f;
		play.joins = std::lround(s.get(module + drones::START_ID, 0.0f)) == drones::WithPlaying;
		play.after = s.get(module + drones::AFTER_ID, static_cast<float>(drones::AFTER));
		play.strength = s.get(module + drones::STRENGTH_ID, static_cast<float>(drones::STRENGTH)) / 100.0;
		for (int d = 0; d < DronePlay::MOST; ++d)
			play.notes[static_cast<std::size_t>(d)] = {pitch(drones::keyId(d)), pitch(drones::noteId(d))};
		return play;
	}
}
