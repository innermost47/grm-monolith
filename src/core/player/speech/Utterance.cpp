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
		constexpr double HELD = 0.45;	// of its time: a consonant whose vowel comes at once still lasts that much (estimate)
		constexpr double GOES = 0.06;	// s, for the breath of a last consonant to be heard as it lets go (estimate)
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

		const Syllable::Sound &lastOf(const Syllable::Group &group)
		{
			int last = 0;
			while (last + 1 < Syllable::MOST && group[last + 1].which >= 0)
				++last;
			return group[last];
		}

		double say(Diction &mouth, const Syllable::Group &group, int first, double at, double share)
		{
			for (int i = first; i < Syllable::MOST && group[i].which >= 0; ++i)
			{
				const double until = at + share * lengthOf(group[i]);
				mouth.say({group[i].which, at, until, group[i].puffed, group[i].placed, group[i].spot});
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
		const double now = mouth.now();
		if (lead == INSTEAD && !ending)
		{
			mouth.end(since);
			left = {};
		}
		else
			since = holding && !ending ? std::max(now, since + HELD * lengthOf(lastOf(left.before))) : now;
		if (lead < 0.0)
			return follow(mouth, next, since, 1.0);
		const double owed = ending ? 0.0 : after(left), wanted = owed + lengthOf(next.before);
		const double share = wanted <= lead ? 1.0 : std::max(LEAST, lead / wanted);
		follow(mouth, next, std::max(since, now + lead - wanted * share), share);
	}

	void Utterance::follow(Diction &mouth, const Syllable &next, double at, double share)
	{
		if (!ending)
			at = close(mouth, at, share);
		mouth.end(at);
		since = at;
		at = say(mouth, next.before, 0, at, share);
		const bool vowel = next.vowels[0].which >= 0;
		if (vowel || next.before[0].which < 0)
			mouth.say({vowel ? next.vowels[0].which : Diction::MOUTH_ITSELF, at, Diction::UNKNOWN, false, next.vowels[0].placed, next.vowels[0].spot});
		holding = !vowel && next.before[0].which >= 0;
		if (holding) // a consonant alone is held, and a mouth that is shut stays so
		{
			const auto &sound = lastOf(next.before);
			since = at - share * lengthOf(sound);
			mouth.end(since);
			mouth.say({sound.which, since, Diction::UNKNOWN, sound.puffed});
		}
		left = next;
		ending = false;
	}

	double Utterance::finish(Diction &mouth)
	{
		if (ending)
			return std::max(0.0, std::min(mouth.until(), mouth.now() + 10.0) - mouth.now());
		if (!holding)
			return close(mouth, mouth.now(), 1.0) - mouth.now();
		// The consonant that was held lets go, and is the end of the word.
		ending = true;
		holding = false;
		const auto &sound = lastOf(left.before);
		const double until = std::max(mouth.now(), since + HELD * lengthOf(sound));
		const bool voiced = SpokenSounds::at(sound.which).voiced;
		mouth.end(since);
		mouth.say({sound.which, since, until, sound.puffed || !voiced});
		return until + (voiced ? 0.0 : GOES) - mouth.now();
	}
}
