// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/SongRenewer.h"
#include <algorithm>
#include <juce_core/juce_core.h>
#include "core/rolls/sung/SongText.h"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	namespace
	{
		constexpr double BACK = 1.0e-6; // quarters

		std::uint32_t seed() { return static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt()); }

		// Whether that note of the loop has been sung: the next one has begun, or it is over. Alone on a note without an end, a voice has said its
		// word long before the loop turns.
		bool past(const Phrase &phrase, std::size_t note, std::size_t first, std::size_t end, double position)
		{
			const auto &one = phrase.notes[note];
			if (end - first == 1)
				return position > one.start + one.length / 2.0;
			return position >= one.end() || (note + 1 < end && position > phrase.notes[note + 1].start);
		}
	}

	SongDicer::Time SongRenewer::timeOf(PatternId pattern) const { return {data.trackGrid(pattern), std::max(1.0, static_cast<double>(data.bpm.load())) / 60.0}; }

	void SongRenewer::begin(Song &song, PatternId pattern, PhraseBank::Shared phrase, double position) const
	{
		const bool same = song.known && song.pattern == pattern;
		song.pattern = pattern;
		song.next.clear();
		song.known = true;
		const auto &notes = phrase->notes;
		song.first = 0;
		song.end = notes.size();
		if (phrase->looping())
		{
			while (song.first < song.end && notes[song.first].start < phrase->loopStart - BACK)
				++song.first;
			while (song.end > song.first && notes[song.end - 1].start >= phrase->loopEnd - BACK)
				--song.end;
		}
		// What somebody has just written is sung once before it goes.
		song.passed = song.first;
		while (song.passed < song.end && notes[song.passed].start <= position)
			++song.passed;
		if (!same)
			song.last = position;
		song.seen = std::move(phrase);
	}

	void SongRenewer::draw(Song &song, const Phrase &phrase) const
	{
		const auto time = timeOf(song.pattern);
		song.next.assign(phrase.notes.size(), std::nullopt);
		const SongText text(phrase, time.grid.barQuarters());
		const auto lines = SongDicer::verse(phrase, time, seed());
		for (std::size_t i = 0; i < lines.size(); ++i)
			if (lines[i])
			{
				const auto notes = text.notesOf(static_cast<int>(i));
				for (std::size_t k = 0; k < std::min(notes.size(), lines[i]->size()); ++k)
					song.next[notes[k]] = (*lines[i])[k];
			}
	}

	void SongRenewer::publish(Song &song, Phrase phrase)
	{
		phrase.diced ? data.phrases.draw(song.pattern, std::move(phrase)) : data.phrases.set(song.pattern, std::move(phrase));
		song.seen = data.phrases.get(song.pattern);
	}

	void SongRenewer::byNotes(Song &song, double position)
	{
		const bool turned = position < song.last - BACK;
		song.last = position;
		auto phrase = *song.seen;
		bool changed = false;
		const auto replace = [&]
		{
			if (song.next.empty())
				draw(song, phrase);
			if (const auto &word = song.next[song.passed])
			{
				changed |= !(phrase.notes[song.passed].word == *word);
				phrase.notes[song.passed].word = *word;
			}
			++song.passed;
		};
		if (turned)
		{
			while (song.passed < song.end)
				replace();
			song.next.clear();
			song.passed = song.first;
		}
		while (song.passed < song.end && past(phrase, song.passed, song.first, song.end, position))
			replace();
		if (changed)
			publish(song, std::move(phrase));
	}

	void SongRenewer::byKeys(Song &song, int module)
	{
		if (std::exchange(song.turns, texts.turns(module)) == texts.turns(module))
			return;
		auto phrase = *song.seen;
		SongDicer::roll(phrase, timeOf(song.pattern), seed());
		publish(song, std::move(phrase));
	}

	void SongRenewer::follow(bool recording)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &song = songs[static_cast<std::size_t>(m)];
			const auto heard = data.heardOn(m), pattern = heard.valid() ? heard : data.shown(m);
			const auto phrase = data.phrases.get(pattern);
			const bool notes = phrase != nullptr && !phrase->notes.empty();
			if (recording || phrase == nullptr || !phrase->voice || !phrase->dice.renews || phrase->dice.tongue == nullptr || phrase->locked[NOTE_LANE] || (notes && (!data.isPlaying.load() || !data.hears(pattern))))
			{
				song = {};
				continue;
			}
			const double position = notes ? data.phrasePositions[static_cast<std::size_t>(m)].load() : 0.0;
			if (notes && position < 0.0)
				continue;
			if (!song.known || !(song.pattern == pattern))
				song.turns = texts.turns(m);
			if (!song.known || song.seen != phrase || !(song.pattern == pattern))
				begin(song, pattern, phrase, position);
			notes ? byNotes(song, position) : byKeys(song, m);
		}
	}
}
