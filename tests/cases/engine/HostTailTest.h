// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The tail told to the host is endless: Bitwig suspends an instrument silent past its tail until its track is
	// clicked, and nothing from the host wakes the plugin's own sequencer (Play after Stop stayed silent).
	class HostTailTest final : public TestCase
	{
	public:
		const char *name() const override { return "HostTail"; }
		bool run() override;
	};
}
