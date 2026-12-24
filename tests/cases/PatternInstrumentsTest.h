// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The instruments of the patterns of a scene, on the sound itself: which are kept, shared, given back, and what the scenes and
	// the session do of them.
	class PatternInstrumentsTest final : public TestCase
	{
	public:
		const char *name() const override { return "PatternInstruments"; }
		bool run() override;
	};
}
