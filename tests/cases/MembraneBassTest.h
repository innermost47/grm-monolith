// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The deep bass of the membrane is a signature of the instrument and must never be lost:
	// the low-frequency energy (below 120 Hz) of struck membranes on low notes may not fall more than
	// 1 dB below what the 0.1 engine produced.
	class MembraneBassTest final : public TestCase
	{
	public:
		const char *name() const override { return "MembraneBass"; }
		bool run() override;
	};
}
