// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerTake.h"
#include <utility>

namespace instrument
{
	void SequencerTake::start()
	{
		finish();
		const int playing = data.phraseScene.load();
		rolling = false;
		tape.arm(true);
		open(playing >= 0 ? playing : data.editedScene.load());
	}

	void SequencerTake::finish()
	{
		if (!isOn())
			return;
		commit();
		tape.arm(false);
		scene = -1;
	}

	void SequencerTake::open(int which)
	{
		scene = which;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &kept = before[static_cast<std::size_t>(t)];
			kept = data.phrases.get(scene, t);
			if (data.phrases.moves(scene, t))
				continue;
			// The curves of a phrase that was put aside stay silent.
			auto phrase = kept != nullptr ? *kept : Phrase{};
			if (kept == nullptr)
				phrase.length = phrase.loopEnd = PHRASE_DEFAULT_BARS * data.grid(scene).barQuarters();
			phrase.curves = {};
			phrase.automates = true;
			data.phrases.set(scene, t, std::move(phrase));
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
				phrases[t] = data.phrases.edit(scene, touch.track);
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
					phrases[i] = data.phrases.edit(scene, t);
				const double position = data.phraseScene.load() == scene ? data.phrasePositions[i].load() : -1.0;
				changed[i] = takes[i].follow(position, phrases[i]) || changed[i];
			}
			if (changed[i])
				data.phrases.set(scene, t, std::move(phrases[i]));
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
			taken[i] = data.phrases.edit(scene, t);
			takes[i].finish(taken[i]);
			const auto &old = before[i];
			const bool opened = old == nullptr || !old->moves(); // for this take
			changed[i] = opened ? taken[i].enabled || taken[i].hasCurves() : !(taken[i] == *old);
			any |= changed[i];
			data.phrases.restore(scene, t, old);
			before[i] = nullptr;
		}
		if (!any)
			return;
		edits.beginSequence(scene);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto i = static_cast<std::size_t>(t); changed[i])
				data.phrases.set(scene, t, std::move(taken[i]));
		edits.endSequence();
	}

	void SequencerTake::advance()
	{
		if (!isOn())
			return;
		const int playing = data.phraseScene.load();
		if (playing >= 0 && playing != scene)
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
