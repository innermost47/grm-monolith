// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The melodic factory presets share one large hall: they must keep ringing after the key goes up. Percussion and
	// the didgeridoo stay close and dry, and are left out.
	class PresetRoomTest final : public TestCase
	{
	public:
		const char *name() const override { return "PresetRoom"; }
		bool run() override;
	};
}
