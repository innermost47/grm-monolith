// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Which tracks of the sequencer are open: that of the module that is worked on until a hand says otherwise, and kept with the session.
	class OpenTracksTest final : public TestCase
	{
	public:
		const char *name() const override { return "OpenTracks"; }
		bool run() override;
	};
}
