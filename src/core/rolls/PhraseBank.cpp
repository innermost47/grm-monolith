// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhraseBank.h"
#include <algorithm>
#include "core/tuning/MusicalScales.h"
#include "core/rolls/PhraseLine.h"

namespace instrument
{
	PhraseBank::Shared PhraseBank::get(PatternId id) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return phrases[slot(id)];
	}

	Phrase PhraseBank::edit(PatternId id) const
	{
		const auto current = get(id);
		return current ? *current : Phrase{};
	}

	void PhraseBank::lend(PatternId id, Phrase phrase)
	{
		prepare(phrase);
		phrase.lent = true;
		publish(id, std::make_shared<const Phrase>(std::move(phrase)));
	}

	void PhraseBank::draw(PatternId id, Phrase phrase)
	{
		prepare(phrase);
		phrase.lent = false;
		phrase.diced = true;
		publish(id, std::make_shared<const Phrase>(std::move(phrase)));
	}

	void PhraseBank::set(PatternId id, Phrase phrase)
	{
		const auto before = get(id);
		prepare(phrase);
		phrase.lent = false;
		phrase.diced = phrase.diced && before != nullptr && before->notes == phrase.notes;
		publish(id, phrase.isUntouched() ? nullptr : std::make_shared<const Phrase>(std::move(phrase)));
	}

	void PhraseBank::prepare(Phrase &phrase) const
	{
		if (!phrase.paint || !scale)
			return phrase.arrange();
		const auto &mode = MusicalScales::all()[static_cast<std::size_t>(scale->load())];
		const auto tonic = root->load();
		PhraseLine::tune(phrase, mode, tonic);
		phrase.arrange();
		PhraseLine::harmonize(phrase, mode, tonic);
	}

	void PhraseBank::retune()
	{
		for (int i = 0; i < PatternId::COUNT; ++i)
		{
			const auto id = PatternId::at(i);
			if (enabled(id))
				if (const auto p = get(id); p && p->paint)
					restore(id, p);
		}
	}

	void PhraseBank::restore(PatternId id, Shared phrase)
	{
		// Undo and pattern copies may come from a different key.
		if (phrase && phrase->paint && scale)
		{
			auto copy = std::make_shared<Phrase>(*phrase);
			prepare(*copy);
			phrase = std::move(copy);
		}
		publish(id, std::move(phrase));
	}

	void PhraseBank::publish(PatternId id, Shared phrase)
	{
		const std::lock_guard<std::mutex> guard(lock);
		const auto i = slot(id);
		live[i].store(phrase.get());
		borrowed[i].store(phrase && phrase->lent);
		unsigned locks = 0;
		if (phrase)
			for (int lane : {NOTE_LANE, int(LfoForce), int(LfoHardness)})
				if (phrase->locked[lane])
					locks |= 1u << lane;
		protection[i].store(locks, std::memory_order_release);
		populated[i].store(phrase && !phrase->notes.empty(), std::memory_order_release);
		playing[i].store(phrase && phrase->enabled, std::memory_order_release);
		holding[i].store(phrase && phrase->enabled && phrase->drone, std::memory_order_release);
		moving[i].store(phrase && phrase->moves(), std::memory_order_release);
		phrases[i].swap(phrase);
		if (phrase)
			retired.push_back(std::move(phrase));
		retired.erase(std::remove_if(retired.begin(), retired.end(), [this](const Shared &old)
									 { return std::none_of(announced.begin(), announced.end(), [&](const auto &a) { return a.load() == old.get(); }); }),
					  retired.end());
	}

	// The announcement is checked against the live pointer again: a writer that swapped in between has either
	// seen it, and keeps the phrase, or the loop takes the new one.
	const Phrase *PhraseBank::acquire(PatternId id)
	{
		auto &current = live[slot(id)];
		auto &mine = announced[static_cast<std::size_t>(id.track)];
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
