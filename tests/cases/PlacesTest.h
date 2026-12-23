// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// An instrument that is no GRM module sits in a place: it is played by its share of the keyboard, by its track and through its
	// delay, each instrument of its set is heard from its own spot in the room, and the mixer, the meters and the separate outputs
	// know it as they know a module. With nobody there, a session and a room are those of the four modules.
	class PlacesTest final : public TestCase
	{
	public:
		const char *name() const override { return "Places"; }
		bool run() override;
	};
}
