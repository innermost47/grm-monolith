// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A track that plays chords: every key it writes sounds as it would under a hand, on the strings the module has for it.
	class TrackChordsTest : public TestCase
	{
	public:
		const char *name() const override { return "TrackChords"; }
		bool run() override;
	};
}
