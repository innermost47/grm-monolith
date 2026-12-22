// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/Palette.hpp"

namespace ui
{
	// All that makes the look of the window: what it is painted with, never where things are nor what they do.
	struct Skin
	{
		const char *name;
		ui::Palette palette;
		std::array<std::uint32_t, 8> modules; // a colour for each, some in advance: there will be more of them one day
		std::uint32_t light = 0xffFFE1B4;	  // what shines on the cloth, the wood and the bamboo
		float matter = 1.0f;				  // how much their grain shows
	};
}
