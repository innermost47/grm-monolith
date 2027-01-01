// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/BolMaker.h"
#include <algorithm>
#include <iterator>
#include "core/player/speech/SyllableSigns.h"

namespace instrument
{
	namespace
	{
		using Cycle = std::vector<const char *>;
		// The sounds of each stroke: d and t behind the teeth, or with the tip curled back; a d that lets go with a breath.
		struct Bol { const char *text, *signs; };
		constexpr Bol BOLS[] = {
			{"dha", "d\xcc\xaa\xca\xb0|a|"}, {"dhin", "d\xcc\xaa\xca\xb0|i|n\xcc\xaa"}, {"dhi", "d\xcc\xaa\xca\xb0|i|"}, {"ta", "t\xcc\xaa|a|"}, {"tin", "t\xcc\xaa|i|n\xcc\xaa"},
			{"tun", "t\xcc\xaa|u|n\xcc\xaa"}, {"na", "n\xcc\xaa|a|"}, {"ge", "\xc9\xa1|e|"}, {"ka", "k|a|"}, {"ti", "\xca\x88|i|"}, {"ra", "\xc9\xbe|a|"}, {"ki", "k|i|"}, {"Ta", "\xca\x88|a|"}};
		const Cycle SIX[] = {{"dha", "dhi", "na", "dha", "tin", "na"}, {"dha", "ge", "na", "dha", "tin", "na"}};
		const Cycle SEVEN[] = {{"tin", "tin", "na", "dhi", "na", "dhi", "na"}};
		const Cycle TEN[] = {{"dhi", "na", "dhi", "dhi", "na", "ti", "na", "dhi", "dhi", "na"}};
		const Cycle EIGHT[] = {{"dha", "dhin", "dhin", "dha", "dha", "dhin", "dhin", "dha", "dha", "tin", "tin", "ta", "ta", "dhin", "dhin", "dha"},
							   {"dha", "ge", "na", "ti", "na", "ka", "dhi", "na"},
							   {"dha", "dha", "ti", "Ta", "dha", "dha", "tun", "na", "ta", "ta", "ti", "Ta", "dha", "dha", "dhi", "na"},
							   {"dha", "ti", "Ta", "dha", "ge", "na", "tin", "na", "ta", "ti", "Ta", "dha", "ge", "na", "dhi", "na"}};
		const Cycle RUN{"ti", "ra", "ki", "Ta"}, FALL{"ti", "ra", "ki", "Ta", "dha"};
		constexpr std::size_t PHRASE = 4, ROOM = 8; // lines; notes, for a last one that falls

		SungWord said(const char *name)
		{
			const auto *bol = std::find_if(std::begin(BOLS), std::end(BOLS), [name](const Bol &b) { return std::string(b.text) == name; });
			SungWord word;
			word.text = juce::String(bol->text).toLowerCase().toStdString();
			word.sounds = SyllableSigns::read(juce::String::fromUTF8(bol->signs));
			word.chosen = true; // not what its letters would be read as
			return word;
		}
		template <std::size_t N> const Cycle &any(const Cycle (&all)[N], Luck &luck) { return all[luck.below(N)]; }
		const Cycle &cycle(int beats, Luck &luck)
		{
			return beats == 7 || beats == 14 ? any(SEVEN, luck) : beats % 5 == 0 ? any(TEN, luck) : beats % 3 == 0 ? any(SIX, luck) : any(EIGHT, luck);
		}
	}

	std::vector<std::vector<SungWord>> BolMaker::draw(const std::vector<VerseMaker::Line> &lines, int beats, std::uint32_t seed)
	{
		Luck luck(seed);
		std::vector<std::vector<SungWord>> all(lines.size());
		const Cycle *now = nullptr;
		std::size_t at = 0, run = 0;
		for (std::size_t i = 0; i < lines.size(); ++i)
		{
			if (now == nullptr || i % PHRASE == 0)
			{
				now = &cycle(beats, luck);
				at = 0;
			}
			const auto &places = lines[i].places;
			const bool falls = (i + 1) % PHRASE == 0 && places.size() >= ROOM;
			for (std::size_t k = 0; k < places.size(); ++k)
			{
				const std::size_t left = places.size() - k;
				const char *name = falls && left <= FALL.size() ? FALL[FALL.size() - left] : places[k].quick ? RUN[run % RUN.size()] : (*now)[at % now->size()];
				run = places[k].quick ? run + 1 : 0;
				++at;
				if (!lines[i].stays)
					all[i].push_back(said(name));
			}
		}
		return all;
	}
}
