// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include "models/Phrase.hpp"

namespace instrument
{
	// The lanes of a phrase an edit touches: the notes (NOTE_LANE), then one per knob, by LfoTarget.
	using PhraseLanes = std::bitset<LfoRateBase>;
	constexpr int NOTE_LANE = LfoNone;

	// A stretch of a phrase, its times counted from its own start.
	struct PhraseClip
	{
		double length = 0.0;
		PhraseLanes lanes;
		Phrase::Notes notes;
		std::array<Phrase::Curve, LfoRateBase> curves;
	};
}
