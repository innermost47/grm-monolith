// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Each pattern's own sound (ticket P, lot 4): kept, saved and read back, copied, cleared; the active pattern
	// and the parameters share one sound (patterns 1-3 made under preset A and 4 under preset B keep theirs); in
	// the patterns' MIDI mode, a pattern starting at its bar line plays its first note with its own sound, a sound
	// solved too late is applied as soon as it is, and models solved from the parameters before they hold the new
	// sound are refused.
	class PatternSoundTest final : public TestCase
	{
	public:
		const char *name() const override { return "PatternSound"; }
		bool run() override;
	};
}
