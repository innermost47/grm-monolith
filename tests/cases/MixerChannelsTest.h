// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Mute and solo of the mixer: a module that is not heard leaves the main mix and its own output without a click, nothing
	// changes for the others, and a mixer left alone changes nothing at all.
	class MixerChannelsTest final : public TestCase
	{
	public:
		const char *name() const override { return "MixerChannels"; }
		bool run() override;
	};
}
