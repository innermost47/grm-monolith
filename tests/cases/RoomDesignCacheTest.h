// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The solver thread's room cache: a solve with it gives the very room a solve without it gives, whatever changed
	// (a module's place, the room, its finish, the sample rate), and a module's change no longer designs the room.
	class RoomDesignCacheTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomDesignCache"; }
		bool run() override;
	};
}
