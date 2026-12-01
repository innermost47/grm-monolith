// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The sequencer and MIDI-learn state must survive save/reload cycles, including sessions saved by
	// version 0.1 where stale copies piled up inside the parameter tree.
	class SessionStateTest final : public TestCase
	{
	public:
		const char *name() const override { return "SessionState"; }
		bool run() override;
	};
}
