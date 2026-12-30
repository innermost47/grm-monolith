// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/midi/MidiDeck.h"
#include "core/sequencer/SequencerTake.h"

namespace instrument
{
	// Rec under a pad: a hit starts the take and the next one ends it, or it lasts as long as the pad is held. On the thread of the
	// interface, window or not.
	class RecordPad
	{
	public:
		RecordPad(MidiDeck &itsDeck, SequencerTake &itsTake) : deck(itsDeck), take(itsTake) {}
		void advance(bool triggers);

	private:
		MidiDeck &deck;
		SequencerTake &take;
		bool holding = false; // the take under way ends with the pad
	};
}
