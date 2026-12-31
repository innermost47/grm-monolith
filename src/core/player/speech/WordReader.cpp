// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/WordReader.h"
#include <algorithm>
#include <utility>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		// What a letter most often says around the world, in signs. Nobody's spelling: a place to start from.
		struct Letter { const char *typed, *signs; };
		constexpr Letter LETTERS[] = {
			{"sh", "\xca\x83"}, {"ch", "t \xca\x83"}, {"th", "\xce\xb8"}, {"ng", "\xc5\x8b"}, {"ou", "u"}, {"oo", "u"}, {"ee", "i"}, {"zh", "\xca\x92"}, {"ny", "\xc9\xb2"}, {"kh", "x"}, {"ph", "f"}, {"qu", "k"},
			{"c", "k"}, {"x", "k s"}, {"r", "\xc9\xbe"}, {"g", "\xc9\xa1"}, {"\xc3\xa9", "e"}, {"\xc3\xa8", "\xc9\x9b"}, {"\xc3\xaa", "\xc9\x9b"}, {"\xc3\xab", "\xc9\x9b"}, {"\xc3\xa0", "a"}, {"\xc3\xa2", "a"}, {"\xc3\xa1", "a"},
			{"\xc3\xa7", "s"}, {"\xc3\xb1", "\xc9\xb2"}, {"\xc3\xbc", "y"}, {"\xc3\xb6", "\xc3\xb8"}, {"\xc3\xa4", "\xc9\x9b"}, {"\xc3\xad", "i"}, {"\xc3\xae", "i"}, {"\xc3\xaf", "i"}, {"\xc3\xb3", "o"}, {"\xc3\xb4", "o"}, {"\xc3\xb2", "\xc9\x94"},
			{"\xc3\xba", "u"}, {"\xc3\xbb", "u"}, {"\xc3\xb9", "u"}, {"\xc3\x9f", "s"}, {"\xc3\xa5", "o"}, {"\xc5\xa1", "\xca\x83"}, {"\xc5\xbe", "\xca\x92"}, {"\xc4\x8d", "t \xca\x83"}};
		constexpr int LONGEST = 2; // letters read together, and characters of one sign
		const juce::String HOLD("_"), HYPHEN("-");

		juce::String lower(const juce::String &text) { return text.toLowerCase(); }

		// The signs from there on, and how many characters they took: nothing for what is no letter.
		std::pair<juce::String, int> signsAt(const juce::String &text, int from)
		{
			if (text[from] == 'y') // a glide before a vowel, a vowel elsewhere
				return {juce::String("aeiou").containsChar(text[from + 1]) || text[from + 1] > 0x7f ? "j" : "i", 1};
			for (int length = LONGEST; length > 0; --length)
			{
				const auto part = text.substring(from, from + length);
				if (part.length() != length)
					continue;
				for (const auto &[typed, signs] : LETTERS)
					if (part == juce::String::fromUTF8(typed))
						return {juce::String::fromUTF8(signs), length};
				if (SpokenSounds::find(part.toRawUTF8()) >= 0)
					return {part, length};
			}
			return {{}, 1};
		}

		std::vector<int> soundsOf(const juce::String &typed)
		{
			std::vector<int> sounds;
			const auto text = lower(typed);
			for (int i = 0; i < text.length();)
			{
				const auto [signs, length] = signsAt(text, i);
				for (const auto &sign : juce::StringArray::fromTokens(signs, " ", ""))
					if (const int sound = sign.isEmpty() ? -1 : SpokenSounds::find(sign.toRawUTF8()); sound >= 0 && (sounds.empty() || sounds.back() != sound)) // letters written twice are one sound
						sounds.push_back(sound);
				i += length;
			}
			return sounds;
		}
		bool vowel(int sound) { return SpokenSounds::at(sound).vowel; }

		bool opens(const juce::String &text, int at)
		{
			const auto [signs, length] = signsAt(text, at);
			juce::ignoreUnused(length);
			const int sound = SpokenSounds::find(signs.upToFirstOccurrenceOf(" ", false, false).toRawUTF8());
			return sound >= 0 && vowel(sound);
		}
	}

	SungWord WordReader::read(const juce::String &typed)
	{
		SungWord word;
		auto text = typed.trim();
		if (text == HOLD)
		{
			word.holds = word.sounds.tied = true;
			return word;
		}
		word.joins = text.endsWith(HYPHEN);
		text = text.trimCharactersAtStart(HYPHEN).trimCharactersAtEnd(HYPHEN);
		word.text = text.toStdString();
		const auto sounds = soundsOf(text);
		const auto first = std::find_if(sounds.begin(), sounds.end(), vowel);
		const auto last = std::find_if(sounds.rbegin(), sounds.rend(), vowel).base();
		std::size_t places[3] = {};
		Syllable::Group *groups[] = {&word.sounds.before, &word.sounds.vowels, &word.sounds.after};
		for (auto it = sounds.begin(); it != sounds.end(); ++it)
		{
			const int part = first == sounds.end() || it < first ? 0 : it < last ? 1 : 2;
			if (part == 1 && !vowel(*it)) // a consonant between two vowels: this was two syllables, the second vowel gives way
				continue;
			if (auto &count = places[part]; count < groups[part]->size())
				(*groups[part])[count++].which = static_cast<std::int8_t>(*it);
		}
		// An h that ends a syllable only says that its vowel is long.
		if (word.sounds.vowels[0].which >= 0 && word.sounds.after[0].which == SpokenSounds::find("h"))
			word.sounds.after = {};
		return word;
	}

	juce::StringArray WordReader::split(const juce::String &word)
	{
		juce::StringArray parts;
		if (word.containsChar('-'))
		{
			parts = juce::StringArray::fromTokens(word, HYPHEN, "");
			parts.removeEmptyStrings();
			return parts;
		}
		const auto text = lower(word);
		// Where each group of vowels begins and ends.
		std::vector<std::pair<int, int>> vowels;
		for (int i = 0; i < text.length();)
		{
			const int length = signsAt(text, i).second;
			if (opens(text, i))
			{
				if (!vowels.empty() && vowels.back().second == i)
					vowels.back().second = i + length;
				else
					vowels.push_back({i, i + length});
			}
			i += length;
		}
		// One consonant goes with what follows, two when they open towards the vowel; what is before them shuts the syllable. A lone e at the end,
		// after a single consonant, stays with its word all the same: only the artist knows whether it is said.
		int from = 0;
		for (std::size_t k = 1; k < vowels.size(); ++k)
		{
			const int left = vowels[k - 1].second, right = vowels[k].first;
			std::vector<int> starts; // of each consonant between them
			for (int i = left; i < right; i += signsAt(text, i).second)
				starts.push_back(i);
			int cut = starts.empty() ? right : starts.back();
			if (starts.size() > 1)
			{
				const auto pair = text.substring(starts[starts.size() - 2], starts.back() + 1);
				if (juce::String("pbtdkgcfv").containsChar(pair[0]) && juce::String("lrw").containsChar(pair[pair.length() - 1]))
					cut = starts[starts.size() - 2];
			}
			parts.add(word.substring(from, cut));
			from = cut;
		}
		parts.add(word.substring(from));
		return parts;
	}

	std::vector<SungWord> WordReader::line(const juce::String &text)
	{
		std::vector<SungWord> words;
		auto tokens = juce::StringArray::fromTokens(text, " \t\r\n", "");
		tokens.removeEmptyStrings();
		for (const auto &token : tokens)
		{
			if (token == HOLD)
			{
				words.push_back(read(token));
				continue;
			}
			const auto parts = split(token);
			for (int i = 0; i < parts.size(); ++i)
			{
				words.push_back(read(parts[i]));
				words.back().joins = i + 1 < parts.size() || token.endsWith(HYPHEN);
			}
		}
		return words;
	}

	juce::String WordReader::spell(const Syllable &sounds)
	{
		juce::String all;
		for (const auto *group : {&sounds.before, &sounds.vowels, &sounds.after})
			for (const auto &sound : *group)
				if (sound.which >= 0)
					all << juce::String(juce::CharPointer_UTF8(SpokenSounds::at(sound.which).symbol));
		return all;
	}

	juce::String WordReader::text(const std::vector<SungWord> &words)
	{
		juce::String all;
		for (const auto &word : words)
			all << (word.holds && all.endsWith(HYPHEN) ? " " : "") << (word.holds ? HOLD : juce::String(juce::CharPointer_UTF8(word.text.c_str()))) << (word.joins ? HYPHEN : juce::String(" "));
		return all.trimEnd();
	}
}
