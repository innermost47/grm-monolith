// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Whatever diverges inside the engine (a body, an exciter, the room), the output stays finite: a broken module
	// is silenced alone while the others keep playing, and a poisoned room costs silence, never the plugin.
	class SafetyNetTest final : public TestCase
	{
	public:
		const char *name() const override { return "SafetyNet"; }
		bool run() override;
	};
}
