// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every knob a module shows enabled is heard, and every knob it greys is not: for each exciter on the body
	// it plays best, each knob is turned from 20 % to 80 % of its travel and the change is measured (level or
	// octave-band shape, while held and after the release).
	class ControlEffectTest final : public TestCase
	{
	public:
		const char *name() const override { return "ControlEffect"; }
		bool run() override;
	};
}
