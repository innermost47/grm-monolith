// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A square-wave LFO on Pan must swing a centred module (measured on its pre-room meter)
	// to the left and right balances given by the pan law at +/- LFO_PAN_DEPTH.
	class PanLfoTest final : public TestCase
	{
	public:
		const char *name() const override { return "PanLfo"; }
		bool run() override;
	};
}
