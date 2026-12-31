// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The factory instruments that hold drones: every note of the melody and every drone speaks in its own register, in tune.
	class DronePresetsTest final : public TestCase
	{
	public:
		const char *name() const override { return "DronePresets"; }
		bool run() override;
	};
}
