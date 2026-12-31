// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// One pair of lungs for each musician: spent along a phrase whatever the notes, filled again in the pauses, never still.
	class BreathingTest final : public TestCase
	{
	public:
		const char *name() const override { return "Breathing"; }
		bool run() override;
	};
}
