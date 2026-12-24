// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/EditHistory.h"
#include "core/PhraseRecorder.h"
#include "core/PhraseTake.h"
#include "models/SequencerData.h"

namespace instrument
{
	// One recording of what the hands do while the sequencer plays: the knobs of the four modules in their curves, over the
	// steps or the phrase of each, and the keys in the phrase that listens. It follows the scene that plays. Interface thread.
	class SequencerTake
	{
	public:
		SequencerTake(SequencerData &sequencer, EditHistory &history, PhraseRecorder &recorder) : data(sequencer), edits(history), tape(recorder) {}

		void start();
		void finish();
		void forget(); // another session is there: nothing of the former one is written in it
		bool isOn() const { return patterns.front().valid(); }
		void advance(); // as often as the window refreshes, or more

	private:
		PatternId played(int track) const; // the one that is heard, or the one that is shown while nothing plays
		void open();
		void commit(); // one step of the history, however many times the loop turned
		void drain();

		SequencerData &data;
		EditHistory &edits;
		PhraseRecorder &tape;
		std::array<PhraseTake, SEQ_TRACKS> takes;
		std::array<PhraseBank::Shared, SEQ_TRACKS> before; // what an undo gives back
		SequencerData::ScenePatterns patterns; // that it writes in
		bool rolling = false;
	};
}
