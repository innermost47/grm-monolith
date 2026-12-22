// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Curves per step: a full bar is the knob's own setting, half a bar half of it; the note, the damper and the
	// body follow; patterns, sessions and the audio thread keep them.
	class StepCurveTest final : public TestCase
	{
	public:
		const char *name() const override { return "StepCurve"; }
		bool run() override;
	};
}
