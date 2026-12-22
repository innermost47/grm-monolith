// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What a drawn player holds is what the module is, and the instrument choice shown belongs to the body.
	class PlayerInstrumentTest final : public TestCase
	{
	public:
		const char *name() const override { return "PlayerInstrument"; }
		bool run() override;
	};
}
