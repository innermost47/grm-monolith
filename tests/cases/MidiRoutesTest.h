// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Several controllers and channels, each given to its own modules: keys, wheels and pedal.
	class MidiRoutesTest final : public TestCase
	{
	public:
		const char *name() const override { return "MidiRoutes"; }
		bool run() override;
	};
}
