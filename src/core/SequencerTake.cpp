// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerTake.h"
#include <utility>

namespace instrument
{
	void SequencerTake::start()
	{
		finish();
		const int playing = data.phrasePattern.load();
		rolling = false;
		tape.arm(true);
		open(playing >= 0 ? playing : data.editedPattern.load());
	}

	void SequencerTake::finish()
	{
		if (!isOn())
			return;
		commit();
		tape.arm(false);
		pattern = -1;
	}

	void SequencerTake::open(int which)
	{
		pattern = which;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &kept = before[static_cast<std::size_t>(t)];
			kept = data.phrases.get(pattern, t);
			if (data.phrases.moves(pattern, t))
				continue;
			// The curves of a phrase that was put aside stay silent.
			auto phrase = kept != nullptr ? *kept : Phrase{};
			if (kept == nullptr)
				phrase.length = phrase.loopEnd = PHRASE_DEFAULT_BARS * data.grid(pattern).barQuarters();
			phrase.curves = {};
			phrase.automates = true;
			data.phrases.set(pattern, t, std::move(phrase));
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
				phrases[t] = data.phrases.edit(pattern, touch.track);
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
					phrases[i] = data.phrases.edit(pattern, t);
				const double position = data.phrasePattern.load() == pattern ? data.phrasePositions[i].load() : -1.0;
				changed[i] = takes[i].follow(position, phrases[i]) || changed[i];
			}
			if (changed[i])
				data.phrases.set(pattern, t, std::move(phrases[i]));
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
			taken[i] = data.phrases.edit(pattern, t);
			takes[i].finish(taken[i]);
			const auto &old = before[i];
			const bool opened = old == nullptr || !old->moves(); // for this take
			changed[i] = opened ? taken[i].enabled || taken[i].hasCurves() : !(taken[i] == *old);
			any |= changed[i];
			data.phrases.restore(pattern, t, old);
			before[i] = nullptr;
		}
		if (!any)
			return;
		edits.beginSequence(pattern);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto i = static_cast<std::size_t>(t); changed[i])
				data.phrases.set(pattern, t, std::move(taken[i]));
		edits.endSequence();
	}

	void SequencerTake::advance()
	{
		if (!isOn())
			return;
		const int playing = data.phrasePattern.load();
		if (playing >= 0 && playing != pattern)
		{
			commit();
			open(playing);
		}
		drain();
		if (rolling && playing < 0)
			return finish();
		rolling = playing >= 0;
	}
}
