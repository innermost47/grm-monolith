// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/MouthScribe.h"
#include <algorithm>
#include <utility>
#include "core/rolls/tongue/TongueSpelling.h"

namespace instrument
{
	namespace
	{
		// s, estimates: fingers that land within TOGETHER meant one thing (as MouthHand hears them); a consonant held LONG is a long one, and past HUMMED a
		// note of its own; a vowel that moves and then stays for SETTLES has become another note; shorter than LEAST, nothing was said.
		constexpr double TOGETHER = 0.06, LONG = 0.35, HUMMED = 0.8, SETTLES = 0.12, LEAST = 0.03;
		bool none(const Syllable::Group &group) { return group[0].which < 0; }
		int countOf(const Syllable::Group &group) { return static_cast<int>(std::find_if(group.begin(), group.end(), [](const auto &s) { return s.which < 0; }) - group.begin()); }
	}

	void MouthScribe::append(Syllable::Group &group, const Syllable::Sound &sound) { group[static_cast<std::size_t>(std::min(countOf(group), Syllable::MOST - 1))] = sound; }

	MouthScribe::Notes MouthScribe::add(const SungTouch &touch, double secondsPerQuarter)
	{
		tempo = secondsPerQuarter;
		if (touch.move.velocity > 0.0)
			velocity = static_cast<float>(touch.move.velocity);
		rewrites |= touch.startsRewrite;
		const Place at{touch.position, touch.song};
		switch (touch.move.what)
		{
		case MouthMove::What::Rest: rest(at); break;
		case MouthMove::What::Leave:
			if (now && touch.note >= 0 && touch.note != now->key)
				begin(touch, at, false);
			else if (!held.empty() && touch.note >= 0 && touch.note != held.back().key)
				held.push_back({at, touch.note});
			break;
		default: none(touch.move.words.vowels) && !none(touch.move.words.before) ? shut(touch) : open(touch);
		}
		return std::exchange(out, {});
	}

	void MouthScribe::emit()
	{
		if (!last)
			return;
		auto &word = last->word;
		if (!word.holds && !word.sounds.silent())
		{
			word.text = TongueSpelling::spell(word.sounds);
			word.chosen = true; // it was said, not read
		}
		if (since(last->from, last->to) >= LEAST)
			out.push_back(*last);
		last.reset();
	}

	void MouthScribe::closes(Place at)
	{
		if (!now)
			return;
		now->to = at;
		// A vowel on its way to another stayed for a moment only: one syllable goes through both.
		if (glides && last && !last->word.holds && since(now->from, at) < SETTLES)
		{
			append(last->word.sounds.vowels, now->word.sounds.vowels[0]);
			last->to = at;
		}
		else
		{
			emit();
			last = std::move(now);
		}
		now.reset();
		glides = false;
		joined = true;
	}

	void MouthScribe::begin(const SungTouch &touch, Place at, bool again)
	{
		const auto &vowels = touch.move.words.vowels;
		const bool moved = !none(vowels) && vowels != voiced;
		const bool young = since(now->from, at) < TOGETHER;
		if (!again && !moved && touch.note == now->key)
			return;
		if (young) // one gesture: a key, and the vowel it came with
		{
			if (touch.note >= 0)
				now->key = touch.note;
			if (moved)
			{
				now->word.sounds.vowels = voiced = vowels;
				now->word.holds = now->word.sounds.tied = false;
			}
			now->velocity = velocity;
			return;
		}
		Note next{at, at, touch.note >= 0 ? touch.note : now->key, velocity};
		const bool tied = !again && !moved;
		if (tied)
			next.word.holds = next.word.sounds.tied = true;
		else
			next.word.sounds.vowels = voiced = moved ? vowels : voiced;
		closes(at);
		glides = moved && !again && touch.move.what == MouthMove::What::Say;
		now = std::move(next);
	}

	void MouthScribe::open(const SungTouch &touch)
	{
		const Place at{touch.position, touch.song};
		const auto &words = touch.move.words;
		if (now && !none(words.before)) // its consonant came a little late
		{
			if (since(now->from, at) < TOGETHER * 2.0)
			{
				if (!touch.move.instead || none(now->word.sounds.before))
					append(now->word.sounds.before, words.before[0]);
				else
					now->word.sounds.before[static_cast<std::size_t>(countOf(now->word.sounds.before) - 1)] = words.before[0];
				return;
			}
			closes(at);
			append(consonants, words.before[0]);
			held = {{at, touch.note}};
		}
		if (now)
			return begin(touch, at, touch.move.what == MouthMove::What::Say && touch.move.velocity > 0.0);
		if (!held.empty())
		{
			if (since(closed, at) > LONG && !none(consonants))
				consonants[static_cast<std::size_t>(countOf(consonants) - 1)].drawn = true;
			hum(at);
		}
		if (joined && last) // the voice went on all the way to here
			last->to = at;
		now = Note{at, at, touch.note >= 0 ? touch.note : last ? last->key : 60, velocity};
		now->word.sounds.before = std::exchange(consonants, {});
		now->word.sounds.vowels = voiced = words.vowels;
		now->startsRewrite = std::exchange(rewrites, false);
		held.clear();
	}

	void MouthScribe::shut(const SungTouch &touch)
	{
		const Place at{touch.position, touch.song};
		const auto &sound = touch.move.words.before[0];
		if (now && since(now->from, at) < TOGETHER) // open for no time: the key came with its consonant, or the mouth went from one consonant to the next
		{
			const auto passed = *std::exchange(now, std::nullopt);
			rewrites |= passed.startsRewrite;
			glides = false;
			if (!none(passed.word.sounds.before))
			{
				consonants = passed.word.sounds.before;
				append(consonants, sound);
				held = {{passed.from, touch.note >= 0 ? touch.note : passed.key}};
				closed = at;
				return;
			}
		}
		closes(at);
		if (held.empty())
		{
			consonants = {};
			append(consonants, sound);
			held.push_back({at, touch.note});
			closed = at;
			return;
		}
		auto &latest = consonants[static_cast<std::size_t>(std::max(0, countOf(consonants) - 1))];
		if (touch.note >= 0 && touch.note != held.back().key)
			since(held.back().from, at) < TOGETHER ? void(held.back().key = touch.note) : held.push_back({at, touch.note});
		if (touch.move.what == MouthMove::What::Sing && sound == latest)
			return;
		if (touch.move.instead || since(closed, at) < TOGETHER)
			latest = sound;
		else
		{
			latest.drawn = since(closed, at) > LONG;
			append(consonants, sound);
		}
		closed = at;
	}

	void MouthScribe::hum(Place at)
	{
		if (held.empty() || none(consonants) || since(held.front().from, at) < HUMMED)
			return;
		if (joined && last)
			last->to = held.front().from;
		for (std::size_t i = 0; i < held.size(); ++i)
		{
			emit();
			last = Note{held[i].from, i + 1 < held.size() ? held[i + 1].from : at, held[i].key >= 0 ? held[i].key : 60, velocity};
			last->startsRewrite = std::exchange(rewrites, false);
			if (i > 0)
				last->word.holds = last->word.sounds.tied = true;
			else
			{
				last->word.sounds.before = std::exchange(consonants, {});
				for (auto &sound : last->word.sounds.before)
					sound.drawn = false; // the note says how long
			}
		}
		joined = true;
	}

	void MouthScribe::rest(Place at)
	{
		closes(at);
		if (!held.empty())
		{
			hum(at);
			if (!none(consonants) && joined && last) // it ends the word
				last->word.sounds.after = std::exchange(consonants, {});
			else if (!none(consonants)) // a sound on its own: sss
			{
				last = Note{held.front().from, at, held.front().key >= 0 ? held.front().key : 60, velocity};
				last->word.sounds.before = std::exchange(consonants, {});
				last->startsRewrite = std::exchange(rewrites, false);
			}
		}
		emit();
		held.clear();
		consonants = {};
		joined = false;
	}

	MouthScribe::Notes MouthScribe::finish(Place at)
	{
		rest(at);
		auto all = std::exchange(out, {});
		*this = {};
		return all;
	}
}
