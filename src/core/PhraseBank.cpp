// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseBank.h"
#include <algorithm>

namespace instrument
{
	PhraseBank::Shared PhraseBank::get(int pattern, int track) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return phrases[slot(pattern, track)];
	}

	Phrase PhraseBank::edit(int pattern, int track) const
	{
		const auto current = get(pattern, track);
		return current ? *current : Phrase{};
	}

	void PhraseBank::set(int pattern, int track, Phrase phrase)
	{
		phrase.arrange();
		restore(pattern, track, phrase.isUntouched() ? nullptr : std::make_shared<const Phrase>(std::move(phrase)));
	}

	void PhraseBank::restore(int pattern, int track, Shared phrase)
	{
		const std::lock_guard<std::mutex> guard(lock);
		const auto i = slot(pattern, track);
		live[i].store(phrase.get());
		playing[i].store(phrase && phrase->enabled, std::memory_order_release);
		moving[i].store(phrase && phrase->moves(), std::memory_order_release);
		phrases[i].swap(phrase);
		if (phrase)
			retired.push_back(std::move(phrase));
		retired.erase(std::remove_if(retired.begin(), retired.end(), [this](const Shared &old)
									 { return std::none_of(announced.begin(), announced.end(), [&](const auto &a) { return a.load() == old.get(); }); }),
					  retired.end());
	}

	void PhraseBank::clear(int pattern)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			restore(pattern, t, nullptr);
	}

	// The announcement is checked against the live pointer again: a writer that swapped in between has either
	// seen it, and keeps the phrase, or the loop takes the new one.
	const Phrase *PhraseBank::acquire(int pattern, int track)
	{
		auto &current = live[slot(pattern, track)];
		auto &mine = announced[static_cast<std::size_t>(track)];
		const Phrase *phrase = current.load();
		for (;;)
		{
			mine.store(phrase);
			const Phrase *check = current.load();
			if (check == phrase)
				return phrase;
			phrase = check;
		}
	}
}
