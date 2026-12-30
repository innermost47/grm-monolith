// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The light of the window is the sound: the same pitches, the same loudness, nothing in silence.
	class LightTest final : public TestCase
	{
	public:
		const char *name() const override { return "Light"; }
		bool run() override;
	};
}
