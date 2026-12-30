// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room must stay linear: fed the real dry mix of loud notes and chords, its output may not differ from the
	// same input scaled far down and back up. Also reports how hard the output stage works on the room's output.
	class RoomLinearityTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomLinearity"; }
		bool run() override;
	};
}
