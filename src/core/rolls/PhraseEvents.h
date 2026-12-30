// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/Phrase.hpp"
#include "models/rolls/PhraseEvent.hpp"

namespace instrument
{
	// What a player does on a drone without letting it go, read in the curves and written there.
	class PhraseEvents
	{
	public:
		static constexpr int KINDS[] = {LfoToot, LfoCall, LfoShut, LfoNose};
		static bool shows(int target); // a drone draws this curve itself: its line, or one of its events
		static std::vector<PhraseEvent> of(const Phrase &phrase); // by kind, then by time
		// At `at`, for as long as it usually lasts. `rest`: travel of its knob, which the curve keeps around it.
		static void write(Phrase &phrase, int target, double at, float rest);
		static PhraseEvent extent(const Phrase &phrase, PhraseEvent event);
		static void move(Phrase &phrase, const PhraseEvent &span, double start, float rest);
		static void remove(Phrase &phrase, const PhraseEvent &event, float rest);
	};
}
