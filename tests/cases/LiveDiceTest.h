// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What nobody has thought of: any instrument, any notes, any knobs moved together, at any moment.
	class LiveDiceTest final : public TestCase
	{
	public:
		const char *name() const override { return "LiveDice"; }
		bool run() override;
	};
}
