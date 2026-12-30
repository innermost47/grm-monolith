// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room's materials: published coefficients within the bounds the network is built for, each surface's
	// choices, the mean absorption of Sabine checked by hand on one room, and the furnishing shortening the
	// reverberation in every band. Prints the reverberation time of the default room per band.
	class RoomMaterialsTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomMaterials"; }
		bool run() override;
	};
}
