// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The application speaks of the person at the desk in the third person, as "the artist": no text of it says "you".
	class ArtistVoiceTest : public TestCase
	{
	public:
		const char *name() const override { return "ArtistVoice"; }
		bool run() override;
	};
}
