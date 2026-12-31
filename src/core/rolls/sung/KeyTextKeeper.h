// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/rolls/PhraseBank.h"
#include "core/rolls/sung/KeyTexts.h"

namespace instrument
{
	class SequencerData;

	// Gives the keys of each module the words of the song it is on: of the pattern that is heard, or shown while nothing plays. On the thread of
	// the interface, window or not.
	class KeyTextKeeper
	{
	public:
		KeyTextKeeper(const SequencerData &sequencer, KeyTexts &keys) : data(sequencer), texts(keys) {}
		void follow(bool recording); // a take writes in the very song that is sung: its words stay in the order they had when it began
		static KeyTexts::Shared read(const Phrase &phrase, double bar);

	private:
		struct Seen
		{
			PatternId pattern;
			PhraseBank::Shared phrase;
			double bar = 0.0;
		};
		const SequencerData &data;
		KeyTexts &texts;
		std::array<Seen, NUM_MODULES> seen;
	};
}
