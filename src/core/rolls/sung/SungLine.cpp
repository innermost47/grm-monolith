// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/SungLine.h"
#include <algorithm>
#include <limits>
#include <utility>
#include "core/engine/Engine.h"
#include "core/player/speech/Utterance.h"
#include "core/rolls/sung/SungTimes.h"

namespace instrument
{
	namespace
	{
		constexpr double TOUCH = SungTimes::TOUCH;
		constexpr double LATE = 1.0 / 16.0;	 // quarters into a note from which its first consonants belong to the past
		constexpr double LEAST = 1.0e-6;
		constexpr double NOBODY = -1.0;

		// More breath, on the same note.
		float strengthOf(const PhraseNote &note) { return note.velocity + (1.0f - note.velocity) * note.word.stress; }
	}

	SungLine::Coming SungLine::following(const Phrase &phrase, double position) const
	{
		const auto after = [&](double from, bool strictly)
		{
			return std::find_if(std::lower_bound(phrase.notes.begin(), phrase.notes.end(), from, [](const PhraseNote &n, double t) { return n.start < t; }), phrase.notes.end(),
								[&](const PhraseNote &n) { return !strictly || n.start > from + LEAST; });
		};
		const double end = phrase.looping() && position < phrase.loopEnd ? phrase.loopEnd : phrase.length;
		if (const auto next = after(position, true); next != phrase.notes.end() && next->start < end)
			return {&*next, next->start - position, sounding && !early && held.end() >= next->start - TOUCH};
		if (!phrase.looping() || position >= phrase.loopEnd)
			return {};
		const auto next = after(phrase.loopStart, false);
		if (next == phrase.notes.end() || next->start >= phrase.loopEnd)
			return {};
		return {&*next, phrase.loopEnd - position + next->start - phrase.loopStart, sounding && !early && held.end() >= phrase.loopEnd - TOUCH && next->start <= phrase.loopStart + TOUCH};
	}

	double SungLine::leadOf(const Coming &next, double pace) const
	{
		return next.note == nullptr || next.note->word.holds ? 0.0 : pace * Utterance::before(next.note->word.sounds, next.joined ? &saying : nullptr);
	}

	void SungLine::begin(int track, const PhraseNote &note, const Syllable &words, double lead, Engine &engine)
	{
		StepTouch touch;
		touch.words = words;
		touch.lead = lead;
		engine.triggerSequencerModule(track, note.note, strengthOf(note), touch);
		held.remember(note);
		saying = words;
		sounding = true;
		told = NOBODY;
	}

	bool SungLine::rest(int track, Engine &engine)
	{
		if (sounding)
			engine.releaseSequencerModule(track);
		told = NOBODY;
		early = false;
		return std::exchange(sounding, false);
	}

	bool SungLine::play(int track, const Phrase &phrase, const PhraseNote *note, const Now &now, Engine &engine)
	{
		bool moved = now.fresh && rest(track, engine);
		if (note != nullptr)
		{
			const bool same = sounding && held.start == note->start && held.note == note->note && (early || !now.turned);
			const bool touches = now.turned ? phrase.looping() && held.end() >= phrase.loopEnd - TOUCH && note->start <= phrase.loopStart + TOUCH : note->start <= held.end() + TOUCH && held.start < note->end();
			if (same)
				moved |= std::exchange(early, false) || held.length != note->length;
			else if (sounding && !early && touches && !(note->word.none() && note->note == held.note)) // without a word, the same note twice is struck twice
			{
				if (note->word.holds)
				{
					engine.saySequencerModule(track, note->word.sounds, Utterance::AT_ONCE);
					if (note->word.sounds.after[0].which >= 0)
						saying.after = note->word.sounds.after;
				}
				else
				{
					if (told != note->start)
						engine.saySequencerModule(track, note->word.sounds, Utterance::AT_ONCE);
					saying = note->word.sounds;
				}
				engine.glideSequencerModule(track, note->note, strengthOf(*note));
				told = NOBODY;
				moved = true;
			}
			else
			{
				rest(track, engine);
				auto words = SungTimes::saidBy(phrase, *note);
				if (now.position > note->start + LATE)
					words.before = {};
				begin(track, *note, words, Utterance::AT_ONCE, engine);
				moved = true;
			}
			held.remember(*note);
		}
		else if (sounding && !early)
			moved |= rest(track, engine);

		const auto next = following(phrase, now.position);
		if (note == nullptr && early && (next.note == nullptr || next.note->start != held.start || next.note->note != held.note)) // it was moved away meanwhile
			moved |= rest(track, engine);
		if (next.note == nullptr || next.in > leadOf(next, now.pace) + LEAST)
			return moved;
		if (next.joined)
		{
			if (std::exchange(told, next.note->start) != next.note->start)
				engine.saySequencerModule(track, next.note->word.sounds, next.in / now.pace);
		}
		else if (!sounding)
		{
			begin(track, *next.note, SungTimes::saidBy(phrase, *next.note), next.in / now.pace, engine);
			early = moved = true;
		}
		return moved;
	}

	double SungLine::untilWords(const Phrase &phrase, double position, double pace) const
	{
		const auto next = following(phrase, position);
		const double left = next.in - leadOf(next, pace);
		return next.note != nullptr && left > LEAST ? left : std::numeric_limits<double>::infinity();
	}
}
