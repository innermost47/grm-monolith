// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/spelling/SyllableCutter.h"
#include <algorithm>
#include <iterator>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		bool vowel(int sound) { return SpokenSounds::at(sound).vowel; }
		bool sings(const SpeltPiece &piece) { return std::any_of(piece.sounds.begin(), piece.sounds.end(), vowel); }
		bool isOne(int sound, const char *const (&symbols)[7])
		{
			return std::any_of(std::begin(symbols), std::end(symbols), [sound](const char *s) { return SpokenSounds::find(s) == sound; });
		}
		// Whether that one opens towards the vowel after another consonant: l, r, a glide.
		bool flows(int sound)
		{
			static constexpr const char *const FLOWS[7] = {"l", "\xca\x81", "\xc9\xb9", "\xc9\xbe", "j", "w", "\xc9\xa5"};
			return isOne(sound, FLOWS);
		}
		bool glides(int sound)
		{
			static constexpr const char *const GLIDES[7] = {"j", "w", "\xc9\xa5", "j", "j", "j", "j"};
			return isOne(sound, GLIDES);
		}
		bool shuts(int sound)
		{
			const auto &s = SpokenSounds::at(sound);
			return !s.vowel && !s.nose && !flows(sound);
		}
	}

	Syllable SyllableCutter::group(const std::vector<int> &sounds)
	{
		Syllable said;
		const auto first = std::find_if(sounds.begin(), sounds.end(), vowel);
		const auto last = std::find_if(sounds.rbegin(), sounds.rend(), vowel).base();
		std::size_t places[3] = {};
		Syllable::Group *groups[] = {&said.before, &said.vowels, &said.after};
		for (auto it = sounds.begin(); it != sounds.end(); ++it)
		{
			const int part = first == sounds.end() || it < first ? 0 : it < last ? 1 : 2;
			if (part == 1 && !vowel(*it)) // a consonant between two vowels: this was two syllables, the second vowel gives way
				continue;
			if (auto &count = places[part]; count < groups[part]->size())
				(*groups[part])[count++].which = static_cast<std::int8_t>(*it);
		}
		return said;
	}

	std::vector<SungWord> SyllableCutter::cut(const juce::String &typed, const std::vector<int> &places, const std::vector<int> &cuts, std::vector<SpeltPiece> pieces)
	{
		std::vector<int> starts; // of each syllable but the first, as letters
		if (!cuts.empty())
			starts = cuts;
		else
		{
			std::ptrdiff_t before = -1;
			for (std::size_t i = 0; i < pieces.size(); ++i)
			{
				if (!sings(pieces[i]))
					continue;
				if (before >= 0)
				{
					// One consonant goes with what follows, and the one before it when it opens towards it.
					std::size_t start = i;
					int taken = 0;
					for (std::size_t k = i; k-- > static_cast<std::size_t>(before) + 1;)
					{
						const auto &sounds = pieces[k].sounds;
						if (sounds.empty())
							continue;
						const int next = taken > 0 ? pieces[start].sounds.front() : -1;
						const bool own = vowel(pieces[i].sounds.front());
						const bool joins = taken == 0 ? own || glides(pieces[i].sounds.front()) : taken == 1 && flows(next) && (shuts(sounds.back()) || glides(next));
						if (!joins)
							break;
						start = k;
						++taken;
					}
					const auto &piece = pieces[start];
					const bool twice = start != i && piece.length == 2 && typed[places[static_cast<std::size_t>(piece.from)]] == typed[places[static_cast<std::size_t>(piece.from + 1)]];
					starts.push_back(piece.from + (twice ? 1 : 0)); // com-ment
				}
				before = static_cast<std::ptrdiff_t>(i);
			}
		}
		std::vector<SungWord> words;
		const int letters = static_cast<int>(places.size());
		std::size_t at = 0;
		for (std::size_t s = 0; s <= starts.size(); ++s)
		{
			const int from = s == 0 ? 0 : starts[s - 1], to = s < starts.size() ? starts[s] : letters;
			std::vector<int> sounds;
			bool mute = false;
			// A piece that stands on a cut goes with the vowel it holds, or with what follows.
			for (; at < pieces.size() && (pieces[at].from + (sings(pieces[at]) ? 1 : pieces[at].length) <= to || s == starts.size()); ++at)
			{
				for (const int sound : pieces[at].sounds)
					if (sounds.empty() || sounds.back() != sound)
						sounds.push_back(sound);
				const auto letter = typed[places[static_cast<std::size_t>(pieces[at].from)]];
				mute |= pieces[at].sounds.empty() && (letter == 'e' || letter == 'E');
			}
			if (!cuts.empty() && mute && std::none_of(sounds.begin(), sounds.end(), vowel))
				sounds.push_back(SpokenSounds::find("\xc9\x99"));
			SungWord word;
			word.sounds = group(sounds);
			if (word.sounds.vowels[1].which >= 0) // a diphthong leans on its first vowel
				word.sounds.vowels[0].drawn = true;
			const int a = s == 0 ? 0 : places[static_cast<std::size_t>(from)], b = s < starts.size() ? places[static_cast<std::size_t>(to)] : typed.length();
			word.text = typed.substring(a, b).trimCharactersAtStart("-").trimCharactersAtEnd("-").toStdString();
			word.joins = s < starts.size();
			words.push_back(std::move(word));
		}
		return words;
	}
}
