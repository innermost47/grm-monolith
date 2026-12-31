// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/winds/MouthGesture.hpp"

namespace instrument
{
	// The vowels an artist can ask a mouth for. Each is a place of the organs, nothing else: choosing one turns the knobs of
	// the mouth, and the sound is whatever comes out of it.
	class Vowels
	{
	public:
		struct Named
		{
			const char *name;
			MouthGesture gesture;
		};
		static constexpr int COUNT = 10, NONE = -1;
		static const std::array<Named, COUNT> &all();
		static int of(const MouthGesture &gesture); // the one these organs make, or NONE
	};
}
