// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The deep bass of the membrane is a signature of the instrument and must never be lost. On struck
	// membranes at low notes, compared with the 0.1 engine: the share of energy below 120 Hz may not fall by
	// more than 1 dB, nor its level by more than 1 dB beyond the master headroom the 0.2 engine keeps.
	class MembraneBassTest final : public TestCase
	{
	public:
		const char *name() const override { return "MembraneBass"; }
		bool run() override;
	};
}
