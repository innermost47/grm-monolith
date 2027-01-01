// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <set>
#include "models/speech/Tongue.hpp"

namespace instrument
{
	enum class RhymeScheme { AABB, ABAB, AABA };

	// The dice of a song: what they speak, how its lines answer each other, and those they leave alone.
	struct SongDice
	{
		std::shared_ptr<const Tongue> tongue; // none until they are thrown
		RhymeScheme scheme = RhymeScheme::AABB;
		bool renews = false; // other words at each turn of the song
		std::set<int> kept;	 // lines
		bool bols = false;	 // no tongue: what tabla players say, a stroke a note

		bool speaks() const { return bols || tongue != nullptr; }

		bool operator==(const SongDice &o) const
		{
			return (tongue == o.tongue || (tongue != nullptr && o.tongue != nullptr && *tongue == *o.tongue)) && scheme == o.scheme && renews == o.renews && kept == o.kept && bols == o.bols;
		}
	};
}
