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
		constexpr double WHOLE = 0.12;	// s, of a vowel whose note is left at once: with its consonants, about what a syllable lasts when it is spoken (estimate)
		constexpr double BRIEF = 0.06;	// s, of that when another syllable waits: still a vowel (estimate)
		constexpr double CATCH = 0.12;	// s, at most, that a syllable waits for the one before (estimate)
		constexpr double PRESSED = 0.6; // of its time: a consonant after such a wait, still clear (estimate)
		constexpr double MADE = 0.75; // of a first consonant, at the most, before it is heard (estimate)
		constexpr double GOES = 0.06;	// s, for the breath of a last consonant to be heard as it lets go (estimate)

		double sumOf(const Syllable::Group &group, int first = 0)
		{
			double sum = 0.0;
			for (int i = first; i < Syllable::MOST && group[i].which >= 0; ++i)
				sum += Utterance::lengthOf(group[i]);
			return sum;
		}

		template <class Group> auto &lastOf(Group &group)
		{
			int last = 0;
			while (last + 1 < Syllable::MOST && group[last + 1].which >= 0)
				++last;
			return group[last];
		}

		double say(Diction &mouth, const Syllable::Group &group, int first, double at, double share, double opening = 1.0)
		{
			for (int i = first; i < Syllable::MOST && group[i].which >= 0; ++i)
			{
				const double until = at + share * (i == first ? opening : 1.0) * Utterance::lengthOf(group[i]);
				mouth.say({group[i].which, at, until, group[i].puffed, group[i].placed, group[i].spot, group[i].shape});
				at = until;
			}
			return at;
		}
	}

	double Utterance::lengthOf(const Syllable::Sound &sound)
	{
		const auto &what = SpokenSounds::at(sound.which);
		return (what.vowel ? GLIDE : CRISP * what.seconds) * (sound.drawn ? DRAWN : 1.0);
	}

	double Utterance::after(const Syllable &s) { return sumOf(s.vowels, 1) + sumOf(s.after); }

	double Utterance::before(const Syllable &s, const Syllable *previous) { return s.tied ? 0.0 : sumOf(s.before) + (previous ? after(*previous) : 0.0); }

	double Utterance::close(Diction &mouth, double at, double share)
	{
		ending = true;
		if (after(left) <= 0.0)
			return at;
		mouth.end(at);
		return say(mouth, left.after, 0, say(mouth, left.vowels, 1, at, share), share);
	}

	double Utterance::settle(Diction &mouth, double now)
	{
		const double latest = now + CATCH, brief = std::max(now, opened + BRIEF);
		if (!whole)
			return now;
		if (!ending)
			return std::min(latest, brief);
		if (over <= latest)
			return std::max(now, over); // the remaining sounds fit: leave them and the vowel before them their full time
		shut = std::min(shut, brief);
		const double owed = after(left);
		over = owed > 0.0 ? close(mouth, shut, std::clamp((latest - shut) / owed, LEAST, 1.0)) : shut;
		return std::clamp(over, now, latest);
	}

	void Utterance::begin(Diction &mouth, const Syllable &next, double lead, double ready)
	{
		const bool silent = !holding && after(left) <= 0.0 && (ending ? over <= mouth.now() : left.silent());
		if (next.tied && !ending)
		{
			left.after = next.after[0].which >= 0 ? next.after : left.after;
			whole = whole || after(left) > 0.0;
			return;
		}
		const double now = mouth.now();
		if (lead == INSTEAD && !ending)
		{
			mouth.end(since);
			left = {};
		}
		else if (ending && over > now && over + sumOf(next.before) <= now + lead)
			since = over; // a written note gives enough warning to finish even a long group
		else
			since = holding && !ending ? std::max(now, since + HELD * lengthOf(lastOf(left.before))) : settle(mouth, now);
		const double owed = ending ? 0.0 : after(left), wanted = owed + sumOf(next.before);
		if (lead < 0.0)
			return follow(mouth, next, since, since > now && wanted > 0.0 && !holding ? std::clamp(1.0 - (since - now) / wanted, PRESSED, 1.0) : 1.0, silent ? 1.0 - MADE * ready : 1.0);
		const double share = wanted <= lead ? 1.0 : std::max(LEAST, lead / wanted), from = now + lead - wanted * share;
		follow(mouth, next, std::max(since, from), since > from && wanted > 0.0 ? std::clamp((now + lead - since) / wanted, LEAST, share) : share);
	}

	void Utterance::follow(Diction &mouth, const Syllable &next, double at, double share, double first)
	{
		if (!ending)
			at = close(mouth, at, share);
		mouth.end(at);
		since = at;
		if (first < 1.0 && next.before[0].which >= 0 && next.vowels[0].which >= 0)
		{
			// The lips can be in place already, but the pressure behind a stop or a labiodental jet still has to build.
			const auto &start = next.before[0];
			const auto &sound = SpokenSounds::at(start.which);
			if (sound.with == ShutLips && !sound.nose && (sound.area == 0.0 || sound.obstacle > 1.0))
				first += (1.0 - first) * std::min(1.0, BRIEF / lengthOf(start));
		}
		at = say(mouth, next.before, 0, at, share, first);
		opened = at;
		const bool vowel = next.vowels[0].which >= 0;
		if (vowel || next.before[0].which < 0)
			mouth.say({vowel ? next.vowels[0].which : Diction::MOUTH_ITSELF, at, Diction::UNKNOWN, false, next.vowels[0].placed, next.vowels[0].spot, next.vowels[0].shape});
		holding = !vowel && next.before[0].which >= 0;
		if (holding) // a consonant alone is held, and a mouth that is shut stays so
		{
			const auto &sound = lastOf(next.before);
			since = at - share * lengthOf(sound);
			mouth.end(since);
			mouth.say({sound.which, since, Diction::UNKNOWN, sound.puffed, false, {}, sound.shape});
		}
		left = next;
		puff = 0.0;
		whole = next.before[0].which >= 0 || after(next) > 0.0;
		ending = false;
	}

	double Utterance::finish(Diction &mouth, double breathes)
	{
		if (ending)
			return std::max(0.0, over + puff - mouth.now());
		if (!holding)
		{
			shut = whole ? std::max(mouth.now(), opened + WHOLE) : mouth.now();
			if (left.after[0].which >= 0) // what shuts the mouth without voice opens it again, or nobody hears which it was
			{
				auto &sound = lastOf(left.after);
				const auto &what = SpokenSounds::at(sound.which);
				if (breathes > 0.0 && !what.vowel && !what.voiced && what.area == 0.0)
				{
					sound.puffed = true;
					puff = 2.0 * GOES * breathes;
				}
			}
			over = close(mouth, shut, 1.0);
			return over + puff - mouth.now();
		}
		// The consonant that was held lets go, and is the end of the word.
		ending = true;
		holding = false;
		const auto &sound = lastOf(left.before);
		const double until = std::max(mouth.now(), since + HELD * lengthOf(sound));
		const bool voiced = SpokenSounds::at(sound.which).voiced;
		mouth.end(since);
		mouth.say({sound.which, since, until, sound.puffed || !voiced, false, {}, sound.shape});
		shut = until;
		over = until + (voiced ? 0.0 : 2.0 * GOES * breathes);
		return over - mouth.now();
	}
}
