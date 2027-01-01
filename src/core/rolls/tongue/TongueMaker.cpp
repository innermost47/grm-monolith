// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/TongueMaker.h"
#include <algorithm>
#include <iterator>
#include <cmath>
#include <cstring>
#include <juce_core/juce_core.h>
#include "core/player/speech/SpokenSounds.h"
#include "core/rolls/tongue/SoundShares.h"
#include "core/rolls/tongue/WordCoiner.h"

namespace instrument
{
	namespace
	{
		// The World Atlas of Language Structures (wals.info): of 244 languages, 64 have nasal vowels (chapter 10, Hajek). Of 486, 61 have simple
		// syllables, 274 moderately complex ones: at most a stop then a liquid or a glide, and one consonant at the end (chapter 12, Maddieson).
		constexpr double NASAL = 64.0 / 244.0, SIMPLE = 61.0 / 486.0, MODERATE = (61.0 + 274.0) / 486.0;
		// Where words are struck (chapter 14, Goedemans and van der Hulst): languages of each kind, in the order of Tongue::Struck.
		constexpr double STRUCK[] = {92.0, 16.0, 12.0, 110.0, 51.0, 220.0};
		// Estimates.
		constexpr double AGREES = 0.2, HAS_ENDS = 0.85, HAS_GROUPS = 0.5, LEAST_CLOSED = 0.12, MORE_CLOSED = 0.2;
		constexpr std::size_t LEAST_VOWELS = 3, LEAST_ONSETS = 6, WORDS = 16, SMALL = 6;
		constexpr int TRIES = 400; // a tongue with few sounds has few small words

		using Share = SoundShare;
		bool has(const std::vector<const Share *> &chosen, const char *signs)
		{
			return std::any_of(chosen.begin(), chosen.end(), [signs](const Share *one) { return std::strcmp(one->signs, signs) == 0; });
		}
		// `over`: what else must have fallen for these to be asked.
		void choose(std::vector<const Share *> &chosen, const std::vector<Share> &all, Luck &luck, double over = 1.0)
		{
			for (const auto &one : all)
			{
				const double share = one.share / over / (one.needs != nullptr ? SoundShares::of(one.needs) : 1.0);
				if ((one.needs == nullptr || has(chosen, one.needs)) && luck.falls(share))
					chosen.push_back(&one);
			}
		}
		void complete(std::vector<const Share *> &chosen, const std::vector<Share> &all, std::size_t least)
		{
			for (const auto &one : all)
				if (chosen.size() < least && one.needs == nullptr && !has(chosen, one.signs))
					chosen.push_back(&one);
		}
		// Which of them this tongue likes best: what is common everywhere more often than not.
		void rank(std::vector<const Share *> &chosen, Luck &luck)
		{
			std::vector<const Share *> ranked;
			while (!chosen.empty())
			{
				double sum = 0.0;
				for (const auto *one : chosen)
					sum += one->share;
				double left = luck.next() * sum;
				auto at = chosen.begin();
				while (at + 1 != chosen.end() && (left -= (*at)->share) >= 0.0)
					++at;
				ranked.push_back(*at);
				chosen.erase(at);
			}
			chosen = std::move(ranked);
		}
		std::vector<const char *> some(std::vector<const char *> from, std::size_t count, Luck &luck)
		{
			std::vector<const char *> taken;
			while (taken.size() < count && !from.empty())
			{
				const auto at = from.begin() + static_cast<std::ptrdiff_t>(luck.below(from.size()));
				taken.push_back(*at);
				from.erase(at);
			}
			return taken;
		}
		template <class Make> void fill(std::vector<Tongue::Word> &words, std::size_t count, Make make)
		{
			for (int tries = 0; words.size() < count && tries < TRIES; ++tries)
				if (auto one = make(); std::none_of(words.begin(), words.end(), [&](const Tongue::Word &w) { return w.said == one.said; }))
					words.push_back(std::move(one));
		}
	}

	Tongue::Sounds TongueMaker::soundsOf(const char *signs)
	{
		Tongue::Sounds sounds;
		for (const auto &sign : juce::StringArray::fromTokens(juce::String::fromUTF8(signs), " ", ""))
			if (const int sound = SpokenSounds::find(sign.toRawUTF8()); sound >= 0)
				sounds.push_back(static_cast<std::int8_t>(sound));
		return sounds;
	}

	Tongue TongueMaker::draw(std::uint32_t seed)
	{
		Luck luck(seed);
		Tongue tongue;
		std::vector<const Share *> vowels, consonants;
		choose(vowels, SoundShares::vowels(), luck);
		complete(vowels, SoundShares::vowels(), LEAST_VOWELS);
		if (luck.falls(NASAL))
			choose(vowels, SoundShares::nasals(), luck, NASAL);
		choose(consonants, SoundShares::consonants(), luck);
		complete(consonants, SoundShares::consonants(), LEAST_ONSETS);
		rank(vowels, luck);
		rank(consonants, luck);
		for (const auto *one : vowels)
			tongue.vowels.push_back(soundsOf(one->signs).front());
		for (const auto *one : consonants)
			tongue.onsets.push_back(soundsOf(one->signs));

		const double shape = luck.next();
		const bool simple = shape < SIMPLE, complex = shape >= MODERATE;
		const auto among = [&](std::initializer_list<const char *> signs)
		{
			std::vector<const char *> found;
			std::copy_if(signs.begin(), signs.end(), std::back_inserter(found), [&](const char *one) { return has(consonants, one); });
			return found;
		};
		if (!simple && (complex || luck.falls(HAS_ENDS)))
		{
			auto ends = among({"n", "m", "\xc5\x8b", "l", "r", "\xc9\xbe", "s"}); // what still rings shuts the most syllables
			if (complex)
				for (const auto *stop : among({"t", "k", "p", "\xca\x83"}))
					ends.push_back(stop);
			for (const auto *one : some(std::move(ends), complex ? 4 : 2, luck))
				tongue.ends.push_back(soundsOf(one).front());
			tongue.closed = tongue.ends.empty() ? 0.0 : std::round(100.0 * (LEAST_CLOSED + MORE_CLOSED * luck.next())) / 100.0;
		}
		if (!simple && (complex || tongue.ends.empty() || luck.falls(HAS_GROUPS)))
		{
			// The mouth only ever opens towards the vowel (Clements, 1990); an s before a stop is the one that often does not.
			for (const auto *stop : among({"p", "t", "k", "b", "d", "\xc9\xa1", "f"}))
				for (const auto *glide : among({"l", "r", "\xc9\xbe", "w"}))
					if (std::strcmp(glide, "l") != 0 || (std::strcmp(stop, "t") != 0 && std::strcmp(stop, "d") != 0)) // one tongue, at one place
						tongue.groups.push_back({soundsOf(stop).front(), soundsOf(glide).front()});
			if (complex && has(consonants, "s"))
				for (const auto *stop : among({"p", "t", "k"}))
					tongue.groups.push_back({soundsOf("s").front(), soundsOf(stop).front()});
		}

		double sum = 0.0;
		for (const double one : STRUCK)
			sum += one;
		double left = luck.next() * sum;
		int kind = 0;
		while (kind < static_cast<int>(Tongue::Struck::Anywhere) && (left -= STRUCK[kind]) >= 0.0)
			++kind;
		tongue.struck = static_cast<Tongue::Struck>(kind);
		tongue.agrees = luck.falls(AGREES);

		WordCoiner coiner(tongue, luck);
		fill(tongue.small, SMALL, [&] { return coiner.small(); });
		fill(tongue.words, WORDS, [&] { return coiner.word(); });
		return tongue;
	}
}
