// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Measures how unevenly the room colours steady tones: level of each channel for one sine per
	// semitone over four octaves, reported as the standard deviation in dB. Guards against regressions.
	class RoomColorationTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomColoration"; }
		bool run() override;
	};
}
