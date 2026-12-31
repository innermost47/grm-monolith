// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/drones/DronePlay.hpp"
#include "models/modules/Settings.hpp"

namespace instrument
{
	class DroneSolver
	{
	public:
		static DronePlay read(const Settings &settings, const std::string &module);
	};
}
