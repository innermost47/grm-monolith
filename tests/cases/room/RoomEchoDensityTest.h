// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room's tail must be dense, never a train of separate echoes (the "grain"): normalised echo density of its
	// impulse response (Abel & Huang, AES 121st Convention, 2006), 1 for a Gaussian-like diffuse tail.
	class RoomEchoDensityTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomEchoDensity"; }
		bool run() override;
	};
}
