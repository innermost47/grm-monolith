// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A module whose Sequencer switch is off, or whose track is stopped, is played by the keys as if its roll were blank.
	class SequencerOffTest final : public TestCase
	{
	public:
		const char *name() const override { return "SequencerOff"; }
		bool run() override;
	};
}
