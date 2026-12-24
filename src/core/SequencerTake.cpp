// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerTake.h"
#include <utility>

namespace instrument
{
	void SequencerTake::start()
	{
		finish();
		rolling = false;
		tape.arm(true);
		open();
	}

	PatternId SequencerTake::played(int track) const
	{
		const auto heard = data.heardOn(track);
		return heard.valid() ? heard : data.shown(track);
	}

	void SequencerTake::finish()
	{
		if (!isOn())
			return;
		commit();
		tape.arm(false);
		patterns = {};
	}

	void SequencerTake::forget()
	{
		tape.arm(false);
		patterns = {};
		takes = {};
		before = {};
	}

	void SequencerTake::open()
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto id = patterns[static_cast<std::size_t>(t)] = played(t);
			auto &kept = before[static_cast<std::size_t>(t)];
			kept = data.phrases.get(id);
			if (data.phrases.moves(id))
				continue;
			// The curves of a phrase that was put aside stay silent.
			auto phrase = kept != nullptr ? *kept : Phrase{};
			if (kept == nullptr)
				phrase.length = phrase.loopEnd = PHRASE_DEFAULT_BARS * data.trackGrid(id).barQuarters();
			phrase.curves = {};
			phrase.automates = true;
			data.phrases.set(id, std::move(phrase));
		}
	}

	void SequencerTake::drain()
	{
		std::array<Phrase, SEQ_TRACKS> phrases;
		std::array<bool, SEQ_TRACKS> changed{};
		PhraseTouch touch;
		while (tape.pull(touch))
		{
			const auto t = static_cast<std::size_t>(touch.track);
			if (!std::exchange(changed[t], true))
				phrases[t] = data.phrases.edit(patterns[t]);
			if (touch.target == LfoNone)
			{
				phrases[t].enabled = true;
				phrases[t].chords |= phrases[t].notes.empty(); // the hands of the keyboard hold several keys
			}
			takes[t].add(touch, phrases[t]);
		}
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (takes[i].waits())
			{
				if (!changed[i])
					phrases[i] = data.phrases.edit(patterns[i]);
				const double position = data.hears(patterns[i]) ? data.phrasePositions[i].load() : -1.0;
				changed[i] = takes[i].follow(position, phrases[i]) || changed[i];
			}
			if (changed[i])
				data.phrases.set(patterns[i], std::move(phrases[i]));
		}
	}

	void SequencerTake::commit()
	{
		drain();
		std::array<Phrase, SEQ_TRACKS> taken;
		std::array<bool, SEQ_TRACKS> changed{};
		bool any = false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			taken[i] = data.phrases.edit(patterns[i]);
			takes[i].finish(taken[i]);
			const auto &old = before[i];
			const bool opened = old == nullptr || !old->moves(); // for this take
			changed[i] = opened ? taken[i].enabled || taken[i].hasCurves() : !(taken[i] == *old);
			any |= changed[i];
			data.phrases.restore(patterns[i], old);
			before[i] = nullptr;
		}
		if (!any)
			return;
		edits.beginSequence(patterns.front().scene);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto i = static_cast<std::size_t>(t); changed[i])
				data.phrases.set(patterns[i], std::move(taken[i]));
		edits.endSequence();
	}

	void SequencerTake::advance()
	{
		if (!isOn())
			return;
		const bool playing = data.heardOn(0).valid();
		bool another = false;
		for (int t = 0; t < SEQ_TRACKS && playing; ++t)
			another |= played(t) != patterns[static_cast<std::size_t>(t)];
		if (another)
		{
			commit();
			open();
		}
		drain();
		if (rolling && !playing)
			return finish();
		rolling = playing;
	}
}
