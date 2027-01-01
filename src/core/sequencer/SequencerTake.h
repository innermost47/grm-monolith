// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <map>
#include "core/rolls/PhraseRecorder.h"
#include "core/rolls/PhraseTake.h"
#include "core/rolls/sung/MouthScribe.h"
#include "core/sequencer/StepTake.h"
#include "models/sequencer/SequencerData.h"
#include "models/dice/TakeRules.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// One recording of what the hands do while the sequencer plays: the knobs of the four modules in their curves, over the steps or
	// the phrase of each, and the keys in the armed tracks or, when none is, in the chosen one: in its phrase, or on its steps. It
	// follows the scene that plays. On the thread of the interface, window or not.
	class SequencerTake
	{
	public:
		SequencerTake(GrmMonolithAudioProcessor &owner, PhraseRecorder &recorder);

		void start();
		void finish();
		void forget(); // another session is there: nothing of the former one is written in it
		bool isOn() const { return patterns.front().valid(); }
		void advance(); // as often as the window refreshes, or more

	private:
		PatternId played(int track) const; // the one that is heard, or the one that is shown while nothing plays
		unsigned listeners() const; // the tracks that take the keys, one bit each
		void listen();
		TakeRules rulesOf(int track) const;
		void open();
		void commit(); // one step of the history, however many times the loop turned
		void drain();
		bool sing(int track, const MouthScribe::Notes &said, Phrase &phrase); // what a mouth that is played said, in the Voice roll
		SungWord wordOf(const PhraseTouch &touch, Phrase &phrase) const; // that a key sang: it no longer waits for a note

		GrmMonolithAudioProcessor &processor;
		SequencerData &data;
		PhraseRecorder &tape;
		std::array<PhraseTake, SEQ_TRACKS> takes;
		std::array<StepTake, SEQ_TRACKS> steps;
		std::array<MouthScribe, NUM_MODULES> scribes;
		std::array<PhraseBank::Shared, SEQ_TRACKS> before; // what an undo gives back
		SequencerData::ScenePatterns patterns; // that it writes in
		bool rolling = false;
	};
}
