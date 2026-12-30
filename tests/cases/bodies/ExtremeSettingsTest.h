// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A knob pushed to its end on one module never silences, nor breaks, the rest of the instrument (an explicit
	// reed once diverged on a heavily damped bar and its NaN muted the whole plugin, 03/12/2026).
	class ExtremeSettingsTest final : public TestCase
	{
	public:
		const char *name() const override { return "ExtremeSettings"; }
		bool run() override;
	};
}
