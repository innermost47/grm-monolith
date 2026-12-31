// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What a flute says of its fingers and its harmonics, and what the two brushes of its roll make it play.
	class FluteFingersTest final : public TestCase
	{
	public:
		const char *name() const override { return "FluteFingers"; }
		bool run() override;
	};
}
