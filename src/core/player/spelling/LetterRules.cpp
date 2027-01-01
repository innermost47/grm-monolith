// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/spelling/LetterRules.h"
#include <cstring>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		struct Sign { const char *ascii, *symbol; };
		constexpr Sign SIGNS[] = {{"S", "\xca\x83"}, {"Z", "\xca\x92"}, {"E", "\xc9\x9b"}, {"O", "\xc9\x94"}, {"@", "\xc9\x99"}, {"2", "\xc3\xb8"}, {"9", "\xc5\x93"}, {"a~", "\xc9\x91\xcc\x83"}, {"e~", "\xc9\x9b\xcc\x83"},
			{"o~", "\xc9\x94\xcc\x83"}, {"9~", "\xc5\x93\xcc\x83"}, {"R", "\xca\x81"}, {"J", "\xc9\xb2"}, {"H", "\xc9\xa5"}, {"g", "\xc9\xa1"}, {"I", "\xc9\xaa"}, {"U", "\xca\x8a"}, {"V", "\xca\x8c"}, {"T", "\xce\xb8"},
			{"D", "\xc3\xb0"}, {"N", "\xc5\x8b"}, {"{", "\xc3\xa6"}, {"3", "\xc9\x9c"}, {"A", "\xc9\x91"}, {"r\\", "\xc9\xb9"}};

		bool isIn(char c, const char *set) { return c != 0 && std::strchr(set, c) != nullptr; }
		bool vowel(char c) { return isIn(c, "aeiouy12567"); }
		bool consonant(char c) { return isIn(c, "bcdfghjklmnpqrstvwxz3"); }

		// One choice of a context, read away from the letters: `step` 1 after them, -1 before.
		bool fits(const std::string &pattern, int k, const std::string &word, int at, int step)
		{
			if (k < 0 || k >= static_cast<int>(pattern.size()))
				return true;
			const bool out = at < 0 || at >= static_cast<int>(word.size());
			const char c = out ? '\0' : word[static_cast<std::size_t>(at)];
			const auto on = [&] { return fits(pattern, k + step, word, at + step, step); };
			const auto ends = [&](const char *ending) { return word.compare(static_cast<std::size_t>(std::min(at, static_cast<int>(word.size()))), std::string::npos, ending) == 0; };
			switch (const char wanted = pattern[static_cast<std::size_t>(k)])
			{
			case '_': return out || (step < 0 && c == '\'');
			case '*': return fits(pattern, k + step, word, at, step) || (consonant(c) && fits(pattern, k, word, at + step, step));
			case 'V': return vowel(c) && on();
			case 'C': return consonant(c) && on();
			case 'E': return isIn(c, "eiy127") && on();
			case 'N': return out || (!vowel(c) && !isIn(c, "mnh"));
			case 'S': return out || ends("s") || ends("88");
			case 'F': return ends("e") || ends("es") || ends("e88");
			default: return c == wanted && on();
			}
		}

		bool around(const char *choices, const std::string &word, int at, int step)
		{
			const std::string all(choices);
			for (std::size_t from = 0;;)
			{
				const auto to = all.find(' ', from);
				const auto one = all.substr(from, to == std::string::npos ? to : to - from);
				if (fits(one, step > 0 ? 0 : static_cast<int>(one.size()) - 1, word, at, step))
					return true;
				if (to == std::string::npos)
					return false;
				from = to + 1;
			}
		}
	}

	LetterRules::LetterRules(const Rule *rules, std::size_t ruleCount, const Word *words, std::size_t wordCount) : table(rules, rules + ruleCount), whole(words, words + wordCount) {}

	std::string LetterRules::plain(char32_t c)
	{
		if (c == U'\'' || c == 0x2019)
			return "'";
		if (c >= U'a' && c <= U'z')
			return std::string(1, static_cast<char>(c));
		struct Accent { char32_t letter; char as; };
		constexpr Accent ACCENTS[] = {{0xe9, '1'}, {0xe8, '2'}, {0xea, '2'}, {0xeb, '2'}, {0xe7, '3'}, {0xf4, '5'}, {0xf6, '5'}, {0x153, '6'}, {0xef, '7'}, {0xee, 'i'}, {0xe0, 'a'}, {0xe2, 'a'}, {0xe4, 'a'}, {0xf9, 'u'}, {0xfb, 'u'}, {0xfc, 'u'}};
		for (const auto &[letter, as] : ACCENTS)
			if (letter == c)
				return std::string(1, as);
		return {};
	}

	std::vector<int> LetterRules::soundsOf(const std::string &signs)
	{
		std::vector<int> sounds;
		for (std::size_t from = 0; from < signs.size();)
		{
			const auto to = std::min(signs.find(' ', from), signs.size());
			const auto one = signs.substr(from, to - from);
			const char *symbol = one.c_str();
			for (const auto &[ascii, other] : SIGNS)
				if (one == ascii)
					symbol = other;
			if (const int sound = SpokenSounds::find(symbol); sound >= 0)
				sounds.push_back(sound);
			from = to + 1;
		}
		return sounds;
	}

	const LetterRules::Word *LetterRules::find(const std::string &word) const
	{
		for (const auto &one : whole)
		{
			std::size_t k = 0;
			const char *c = one.typed;
			for (; *c != 0; ++c)
				if (*c != '|' && (k >= word.size() || word[k++] != *c))
					break;
			if (*c == 0 && k == word.size())
				return &one;
		}
		return nullptr;
	}

	bool LetterRules::known(const std::string &word) const { return find(word) != nullptr; }

	void LetterRules::letters(const std::string &word, int from, int to, std::vector<SpeltPiece> &into) const
	{
		if (const auto *one = find(word.substr(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from))))
		{
			const std::string typed(one->typed), signs(one->sounds);
			for (std::size_t a = 0, b = 0; a <= typed.size();)
			{
				const auto endA = std::min(typed.find('|', a), typed.size()), endB = std::min(signs.find('|', b), signs.size());
				into.push_back({from, static_cast<int>(endA - a), soundsOf(signs.substr(b, endB - b))});
				from += static_cast<int>(endA - a);
				a = endA + 1;
				b = std::min(endB + 1, signs.size());
			}
			return;
		}
		for (int at = from; at < to;)
		{
			const auto fitting = [&](const Rule &rule)
			{
				const int length = static_cast<int>(std::strlen(rule.letters));
				return at + length <= to && word.compare(static_cast<std::size_t>(at), static_cast<std::size_t>(length), rule.letters) == 0 && around(rule.after, word, at + length, 1) && around(rule.before, word, at - 1, -1);
			};
			const Rule *found = nullptr;
			for (const auto &rule : table)
				if (rule.letters[0] == word[static_cast<std::size_t>(at)] && fitting(rule))
				{
					found = &rule;
					break;
				}
			const int length = found ? static_cast<int>(std::strlen(found->letters)) : 1;
			into.push_back({at, length, found ? soundsOf(found->sounds) : std::vector<int>{}});
			at += length;
		}
	}

	std::vector<SpeltPiece> LetterRules::read(const std::string &word) const
	{
		std::vector<SpeltPiece> pieces;
		const int length = static_cast<int>(word.size());
		if (known(word))
		{
			letters(word, 0, length, pieces);
			return pieces;
		}
		for (int from = 0; from < length;) // what an apostrophe joins is read as the words it joins
		{
			const auto mark = word.find('\'', static_cast<std::size_t>(from));
			const int to = mark == std::string::npos ? length : static_cast<int>(mark);
			letters(word, from, to, pieces);
			if (to < length)
				pieces.push_back({to, 1, {}});
			from = to + 1;
		}
		return pieces;
	}
}
