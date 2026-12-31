// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// A stretch of a phrase, its times counted from its own start.
	struct PhraseClip
	{
		double length = 0.0;
		PhraseLanes lanes;
		Phrase::Notes notes;
		std::array<Phrase::Curve, PHRASE_LANES> curves;
		std::vector<BreathMark> breaths;
	};
}
