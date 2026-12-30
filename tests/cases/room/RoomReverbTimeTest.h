// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room decays as the room it stands for: reverberation time per band, the free decay after a sine measured
	// by Schroeder's backward integration (T30, ISO 3382-1), against Sabine with the air's absorption (ISO 9613-1).
	class RoomReverbTimeTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomReverbTime"; }
		bool run() override;
	};
}
