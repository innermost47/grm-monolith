// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A singer pushed by the hand: the key gives the attack, then the wheel or a breath controller has the breath; the belly leans on
	// the first instant of a note and lets go.
	class VoicePushTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoicePush"; }
		bool run() override;
	};
}
