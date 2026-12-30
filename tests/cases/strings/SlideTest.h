// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// TB-303 style slide (ticket S1): a step's gate cycles Off -> Note -> Slide -> Off and is saved with the project,
	// a track transposes as a whole within the note range, a held note glides to its next note with the 303's time
	// constant and lands on it, and through the sequencer a slid note brings no new attack.
	class SlideTest final : public TestCase
	{
	public:
		const char *name() const override { return "Slide"; }
		bool run() override;
	};
}
