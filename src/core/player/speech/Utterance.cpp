// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Utterance.h"
#include <algorithm>
#include "core/player/speech/Diction.h"
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr double CRISP = 1.1;	// sung, a consonant takes a little longer than said (estimate)
		constexpr double DRAWN = 2.0;	// a long one (estimate)
		constexpr double GLIDE = 0.16;	// s, of a second vowel: singers stay on the first, and leave it late (estimate)
		constexpr double LEAST = 0.35;	// of its time: said faster, a consonant is lost (estimate)

		double lengthOf(const Syllable::Sound &sound)
		{
			const auto &what = SpokenSounds::at(sound.which);
			return (what.vowel ? GLIDE : CRISP * what.seconds) * (sound.drawn ? DRAWN : 1.0);
		}

		double lengthOf(const Syllable::Group &group, int first = 0)
		{
			double sum = 0.0;
			for (int i = first; i < Syllable::MOST && group[i].which >= 0; ++i)
				sum += lengthOf(group[i]);
			return sum;
		}

		double say(Diction &mouth, const Syllable::Group &group, int first, double at, double share)
		{
			for (int i = first; i < Syllable::MOST && group[i].which >= 0; ++i)
			{
				const double until = at + share * lengthOf(group[i]);
				mouth.say({group[i].which, at, until, group[i].puffed});
				at = until;
			}
			return at;
		}
	}

	double Utterance::after(const Syllable &s) { return lengthOf(s.vowels, 1) + lengthOf(s.after); }

	double Utterance::before(const Syllable &s, const Syllable *previous) { return s.tied ? 0.0 : lengthOf(s.before) + (previous ? after(*previous) : 0.0); }

	double Utterance::close(Diction &mouth, double at, double share)
	{
		ending = true;
		if (after(left) <= 0.0)
			return at;
		mouth.end(at);
		return say(mouth, left.after, 0, say(mouth, left.vowels, 1, at, share), share);
	}

	void Utterance::begin(Diction &mouth, const Syllable &next, double lead)
	{
		if (next.tied && !ending)
		{
			left.after = next.after[0].which >= 0 ? next.after : left.after;
			return;
		}
		const double now = mouth.now(), owed = ending ? 0.0 : after(left), wanted = owed + lengthOf(next.before);
		const double share = lead < 0.0 || wanted <= lead ? 1.0 : std::max(LEAST, lead / wanted);
		double at = std::max(now, lead < 0.0 ? now : now + lead - wanted * share);
		if (!ending)
			at = close(mouth, at, share);
		mouth.end(at);
		at = say(mouth, next.before, 0, at, share);
		const bool vowel = next.vowels[0].which >= 0;
		if (vowel || next.before[0].which < 0)
			mouth.say({vowel ? next.vowels[0].which : Diction::MOUTH_ITSELF, at, Diction::UNKNOWN});
		else // a consonant alone is held, if air goes through it
		{
			int last = 0;
			while (last + 1 < Syllable::MOST && next.before[last + 1].which >= 0)
				++last;
			const auto &held = SpokenSounds::at(next.before[last].which);
			if (held.area > 0.0 || held.nose)
			{
				mouth.end(at - share * lengthOf(next.before[last]));
				mouth.say({next.before[last].which, at - share * lengthOf(next.before[last]), Diction::UNKNOWN});
			}
		}
		left = next;
		ending = false;
	}

	double Utterance::finish(Diction &mouth)
	{
		if (ending)
			return std::max(0.0, std::min(mouth.until(), mouth.now() + 10.0) - mouth.now());
		return close(mouth, mouth.now(), 1.0) - mouth.now();
	}
}
