// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Saved with the session as numbers: new ones are added at the end.
	enum SkinId { SkinLacquer, SkinNight, SkinMoss, SkinEmbers, SkinGlacier, SkinCount };
	enum CharacterId { CharacterPlayer, CharacterEnso, CharacterStones, CharacterReeds, CharacterLantern, CharacterCount };

	// The look of a project at one moment.
	struct LookValues
	{
		int skin = SkinLacquer;					  // of the window
		std::array<int, NUM_MODULES> skins{};	  // of each module: 0, the one of the window; else 1 + its SkinId
		std::array<int, NUM_MODULES> characters{}; // CharacterId, who plays it on the stage

		int skinOf(int module) const
		{
			const int own = skins[static_cast<std::size_t>(module)];
			return own > 0 ? own - 1 : skin;
		}
		bool operator==(const LookValues &o) const { return skin == o.skin && skins == o.skins && characters == o.characters; }
		bool operator!=(const LookValues &o) const { return !(*this == o); }
	};

	// The look belongs to the project, not to the computer: a session finds its mood again, and two windows open side by side
	// may each have their own. Written by the interface, read by whichever thread saves the session.
	struct Look
	{
		std::atomic<int> skin{SkinLacquer};
		std::array<std::atomic<int>, NUM_MODULES> skins{}, characters{};

		LookValues read() const
		{
			LookValues v;
			v.skin = skin.load();
			for (std::size_t m = 0; m < skins.size(); ++m)
			{
				v.skins[m] = skins[m].load();
				v.characters[m] = characters[m].load();
			}
			return v;
		}
	};
}
