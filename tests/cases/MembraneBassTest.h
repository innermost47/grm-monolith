// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The deep bass of the membrane is a signature of the instrument and must never be lost. On struck
	// membranes at low notes, in the modules' dry mix (before the room), against the reference measured on
	// 09/12/2026: neither the share of energy below 120 Hz nor its level may fall by more than 1 dB.
	class MembraneBassTest final : public TestCase
	{
	public:
		const char *name() const override { return "MembraneBass"; }
		bool run() override;
	};
}
