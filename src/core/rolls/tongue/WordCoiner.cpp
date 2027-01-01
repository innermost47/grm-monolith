// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/WordCoiner.h"
#include <algorithm>
#include <cstring>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		// Estimates: how often, 0 to 1. Frequent words are short (Zipf, 1945).
		constexpr double TWO_SYLLABLES = 0.72, BARE_FIRST = 0.12, BARE_SMALL = 0.25, GROUPED = 0.18;

		bool among(const char *sign, const std::vector<const char *> &signs)
		{
			return std::any_of(signs.begin(), signs.end(), [sign](const char *one) { return std::strcmp(one, sign) == 0; });
		}
		// i e ɛ y ø œ ĩ ẽ; then a ã ə ɨ, that go with either side.
		bool front(std::int8_t v) { return among(SpokenSounds::at(v).symbol, {"i", "e", "\xc9\x9b", "y", "\xc3\xb8", "\xc5\x93", "\xc4\xa9", "\xe1\xba\xbd"}); }
		bool either(std::int8_t v) { return among(SpokenSounds::at(v).symbol, {"a", "\xc3\xa3", "\xc9\x99", "\xc9\xa8"}); }

		void put(Syllable::Group &group, const Tongue::Sounds &sounds)
		{
			for (std::size_t i = 0; i < std::min(group.size(), sounds.size()); ++i)
				group[i].which = sounds[i];
		}
		std::int8_t lastOf(const Syllable::Group &group)
		{
			std::int8_t last = -1;
			for (const auto &sound : group)
				if (sound.which >= 0)
					last = sound.which;
			return last;
		}
	}

	Syllable WordCoiner::syllable(Side side, bool bare)
	{
		Syllable made;
		if (!bare)
			put(made.before, !tongue.groups.empty() && luck.falls(GROUPED) ? luck.one(tongue.groups) : luck.early(tongue.onsets));
		Tongue::Sounds vowels;
		for (const auto v : tongue.vowels)
			if (side == Side::Any || either(v) || front(v) == (side == Side::Front))
				vowels.push_back(v);
		made.vowels[0].which = luck.early(vowels.empty() ? tongue.vowels : vowels);
		if (!tongue.ends.empty() && luck.falls(tongue.closed))
			made.after[0].which = luck.one(tongue.ends);
		return made;
	}

	Tongue::Word WordCoiner::small()
	{
		auto one = syllable(Side::Any, luck.falls(BARE_SMALL));
		one.after = {};
		return {{one}, Tongue::Word::SMALL};
	}

	Tongue::Word WordCoiner::word(const Syllable *rhyme)
	{
		const int count = luck.falls(TWO_SYLLABLES) ? 2 : 3;
		const auto side = !tongue.agrees ? Side::Any : luck.falls(0.5) ? Side::Front : Side::Back;
		Tongue::Word made;
		for (int i = 0; i < count; ++i)
			made.said.push_back(syllable(side, i == 0 && luck.falls(BARE_FIRST)));
		if (rhyme != nullptr)
		{
			made.said.back().vowels = rhyme->vowels;
			made.said.back().after = rhyme->after;
		}
		for (std::size_t i = 1; i < made.said.size(); ++i)
			if (made.said[i].before[0].which == lastOf(made.said[i - 1].after)) // the same consonant twice is one
				made.said[i - 1].after = {};
		const int places[] = {0, 1, count - 3, count - 2, count - 1, static_cast<int>(luck.below(static_cast<std::size_t>(count)))};
		made.struck = std::clamp(places[static_cast<int>(tongue.struck)], 0, count - 1);
		return made;
	}
}
