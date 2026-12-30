// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A gesture moves several knobs, each by its own amount, in any module; a knob follows one gesture, and gestures never
	// move each other in a circle.
	class GestureRoutesTest final : public TestCase
	{
	public:
		const char *name() const override { return "GestureRoutes"; }
		bool run() override;
	};
}
