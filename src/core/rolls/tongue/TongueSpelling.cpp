// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/TongueSpelling.h"
#include <cstring>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr float STRESS = 0.35f; // of the syllable a word is struck on (estimate)
		struct Letters { const char *sign, *typed; };
		constexpr Letters LETTERS[] = {{"\xca\x83", "sh"}, {"\xca\x92", "zh"}, {"\xc9\xb2", "ny"}, {"\xc5\x8b", "ng"}, {"x", "kh"}, {"\xc9\xbe", "r"}, {"\xc9\xa1", "g"}, {"y", "\xc3\xbc"}, {"\xc3\xb8", "\xc3\xb6"}, {"\xc9\x9b", "\xc3\xa8"}, {"\xc9\x94", "\xc3\xb2"}, {"j", "y"}};

		const char *lettersOf(const char *sign)
		{
			for (const auto &[own, typed] : LETTERS)
				if (std::strcmp(own, sign) == 0)
					return typed;
			return sign;
		}
	}
	std::string TongueSpelling::spell(const Syllable &said)
	{
		std::string text;
		for (const auto *group : {&said.before, &said.vowels, &said.after})
		{
			std::string part;
			for (const auto &sound : *group)
				if (sound.which >= 0)
					part += lettersOf(SpokenSounds::at(sound.which).symbol);
			text += part == "tsh" ? "ch" : part;
		}
		return text;
	}


	std::vector<SungWord> TongueSpelling::of(const Tongue::Word &word)
	{
		std::vector<SungWord> written;
		for (std::size_t i = 0; i < word.said.size(); ++i)
		{
			SungWord one;
			one.text = spell(word.said[i]);
			one.sounds = word.said[i];
			one.joins = i + 1 < word.said.size();
			one.chosen = true; // it was made of sounds, not of letters
			one.stress = static_cast<int>(i) == word.struck ? STRESS : 0.0f;
			written.push_back(std::move(one));
		}
		return written;
	}
}
