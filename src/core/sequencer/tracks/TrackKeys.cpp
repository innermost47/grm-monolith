// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/tracks/TrackKeys.h"
#include "core/engine/Engine.h"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	bool TrackKeys::play(int track, const Phrase &phrase, double position, double since, bool turned, Engine &engine)
	{
		// The last stroke on a key holds it, the last keys struck come first.
		std::array<const PhraseNote *, MIDI_KEY_COUNT> asked{};
		std::array<int, MIDI_KEY_COUNT> order;
		int count = 0;
		phrase.eachSounding(position, [&](const PhraseNote &note)
		{
			if (phrase.audibleFrom(note, [&](int key) { return engine.strokeGroup(track, key); }) > position)
				return true;
			const int key = phrase.drawnRoll() && engine.strokeGroup(track, note.note) < 0 ? phrase.anchor(note) : note.note;
			auto &stroke = asked[static_cast<std::size_t>(key - MIDI_NOTE_MIN)];
			if (stroke == nullptr && engine.parts().sings(track, key))
			{
				stroke = &note;
				order[static_cast<std::size_t>(count++)] = key;
			}
			return true;
		});

		active.fill(nullptr);
		std::bitset<MIDI_KEY_COUNT> busy;
		for (int i = 0; i < count; ++i)
			busy.set(order[i]);
		std::bitset<MIDI_KEY_COUNT> joined;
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
				held.start = note->start;
				held.length = note->length;
				if (held.note >= 0)
				{
					busy.set(held.note);
					active[held.note] = note;
				}
				continue;
			}
			if (held.note >= 0)
			{
				if (phrase.drawnRoll() && engine.joinsStrokes(track) && !turned && !note)
					joined.set(k);
				else
					engine.releaseSequencerKey(track, held.note);
			}
			down.reset(k);
			moved = true;
		}
		while (count > 0)
		{
			const int key = order[static_cast<std::size_t>(--count)];
			const auto k = static_cast<std::size_t>(key - MIDI_NOTE_MIN);
			const auto &note = *asked[k];
			if (down[k])
				continue;
			StepTouch touch;
			touch.hardness = note.contact;
			const bool fixed = phrase.locked[NOTE_LANE] || phrase.drone || key != note.note;
			const int sounding = fixed ? key : engine.accompanyingKey(track, key, busy);
			if (!active[sounding] && engine.takesStroke(track, note.note, {sounding, note.velocity, touch, phrase.locked[NOTE_LANE], true}))
			{
				notes[k].remember(note);
				notes[k].note = sounding;
				busy.set(sounding);
				active[sounding] = &note;
				anchors[sounding] = key;
				down.set(k);
				moved = true;
				continue;
			}
			// The source key owns the lifetime. Release the actual key, even if Feel
			// is switched off or the scale changes while the chord still rings.
			const float effort = engine.writtenEffort(track, note.velocity, phrase.locked[NOTE_LANE]);
			const int target = effort <= 0.0f ? key : sounding;
			notes[k].remember(note);
			notes[k].note = -1; // a rest lasts for the whole written event, not just this audio block
			if (effort > 0.0f && !active[target])
			{
				engine.pressSequencerKey(track, target, effort, note.contact);
				busy.set(target);
				active[target] = &note;
				anchors[target] = key;
				notes[k].note = target;
			}
			down.set(k);
			moved = true;
		}
		if (joined.any())
			for (std::size_t k = 0; k < joined.size(); ++k)
				if (joined[k] && !active[notes[k].note])
					engine.releaseSequencerKey(track, notes[k].note);
		return moved;
	}

	bool TrackKeys::lift(int track, Engine &engine)
	{
		active.fill(nullptr);
		if (down.none())
			return false;
		for (std::size_t k = 0; k < down.size(); ++k)
			if (down[k] && notes[k].note >= 0)
				engine.releaseSequencerKey(track, notes[k].note);
		down.reset();
		return true;
	}
}
