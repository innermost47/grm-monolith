// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room keeps the diffuse-field balance of Hopkins-Stryker: reverberant against direct energy equal to
	// (rc / r)^2 for a listener at r from the source, rc the critical distance of the room.
	class RoomDirectToReverberantTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomDirectToReverberant"; }
		bool run() override;
	};
}
