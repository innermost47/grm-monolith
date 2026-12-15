// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Gain staging: every body played by its natural exciter at the default force and full velocity stays below
	// the per-voice compressor (nothing is crushed) yet well above a weak level; and changing a ringing body
	// (material) never makes the output jump.
	class LevelCalibrationTest final : public TestCase
	{
	public:
		const char *name() const override { return "LevelCalibration"; }
		bool run() override;
	};
}
