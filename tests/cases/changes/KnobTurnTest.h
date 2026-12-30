// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A knob turned by a hand while its body sounds: the sound changes, it never crackles.
	class KnobTurnTest final : public TestCase
	{
	public:
		const char *name() const override { return "KnobTurn"; }
		bool run() override;
	};
}
