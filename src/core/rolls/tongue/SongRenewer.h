// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/rolls/PhraseBank.h"
#include "core/rolls/sung/KeyTexts.h"
#include "core/rolls/tongue/SongDicer.h"

namespace instrument
{
	class SequencerData;

	// Songs whose words change at each turn. A syllable is replaced once it has been sung, so that the next turn is written before it comes and
	// nothing changes under a voice. When no note is written, the keys go round the text, and it changes as they say its last word. On the
	// thread of the interface, window or not.
	class SongRenewer
	{
	public:
		SongRenewer(SequencerData &sequencer, const KeyTexts &sung) : data(sequencer), texts(sung) {}
		void follow(bool recording); // often

	private:
		struct Song
		{
			PatternId pattern;
			PhraseBank::Shared seen;
			std::vector<std::optional<SungWord>> next; // of each note, for the turn to come; empty: not drawn yet
			std::size_t first = 0, end = 0;			   // the notes of the loop
			std::size_t passed = 0;					   // up to there, they have been sung and replaced
			double last = 0.0;						   // position, quarters
			unsigned turns = 0;						   // of the keys
			bool known = false;
		};
		void begin(Song &song, PatternId pattern, PhraseBank::Shared phrase, double position) const;
		void byNotes(Song &song, double position);
		void byKeys(Song &song, int module);
		void draw(Song &song, const Phrase &phrase) const;
		void publish(Song &song, Phrase phrase);
		SongDicer::Time timeOf(PatternId pattern) const;

		SequencerData &data;
		const KeyTexts &texts;
		std::array<Song, NUM_MODULES> songs;
	};
}
