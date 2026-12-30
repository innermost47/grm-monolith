// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A module played by the key coming back up, its pedal and velocity, and aftertouch on held notes.
	class TouchTest final : public TestCase
	{
	public:
		const char *name() const override { return "Touch"; }
		bool run() override;
	};
}
