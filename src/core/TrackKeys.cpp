// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/TrackKeys.h"
#include "core/Engine.h"
#include "models/Phrase.hpp"

namespace instrument
{
	bool TrackKeys::play(int track, const Phrase &phrase, double position, double since, bool turned, Engine &engine)
	{
		// The last stroke on a key holds it, the last keys struck come first.
		std::array<const PhraseNote *, MIDI_KEY_COUNT> asked{}, order;
		int count = 0;
		phrase.eachSounding(position, [&](const PhraseNote &note)
		{
			auto &key = asked[static_cast<std::size_t>(note.note - MIDI_NOTE_MIN)];
			if (key == nullptr && engine.sings(track, note.note))
				order[static_cast<std::size_t>(count++)] = key = &note;
			return true;
		});

		bool moved = false;
		for (std::size_t k = 0; k < down.size(); ++k)
		{
			if (!down[k])
				continue;
			auto &held = notes[k];
			const auto *note = asked[k];
			bool stays = note != nullptr;
			if (stays && turned)
			{
				// A breath that fills the loop goes on across its seam, a string is struck again, unless its key was held there.
				const bool seam = phrase.looping() && held.end() >= phrase.loopEnd && note->start <= phrase.loopStart;
				stays = (seam && note->tied) || (engine.keepsDriving(track) && (seam || note->start == held.start));
			}
			else if (stays)
				stays = note->start == held.start || note->start <= since; // the same note, or one a hand has just moved
			if (stays)
			{
				moved |= note->length != held.length;
				held = *note;
				continue;
			}
			engine.releaseSequencerKey(track, held.note);
			down.reset(k);
			moved = true;
		}
		while (count > 0)
		{
			const auto &note = *order[static_cast<std::size_t>(--count)];
			const auto k = static_cast<std::size_t>(note.note - MIDI_NOTE_MIN);
			if (down[k])
				continue;
			engine.pressSequencerKey(track, note.note, note.velocity);
			notes[k] = note;
			down.set(k);
			moved = true;
		}
		return moved;
	}

	bool TrackKeys::lift(int track, Engine &engine)
	{
		if (down.none())
			return false;
		for (std::size_t k = 0; k < down.size(); ++k)
			if (down[k])
				engine.releaseSequencerKey(track, notes[k].note);
		down.reset();
		return true;
	}
}
