// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Articulators.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/winds/VocalConstants.hpp"
#include "core/player/AirwayAcoustics.h"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/voice/SingerAirways.h"

namespace instrument
{
	namespace
	{
		constexpr double FIRST_OVER_NOTE = 1.1; // the folds sing best just under the first resonance
		constexpr int EAR_STEPS = 9;			 // halvings of the way: a five hundredth of it
		constexpr double PARTED = 0.12;			 // of the lips' travel: closer than that, someone hums and keeps them there (estimate)
		constexpr double SOLVE_SECONDS = 1.2e-3;
		constexpr double ARRIVED = 1e-4;		 // of an organ's travel

		bool arrived(const MouthGesture &a, const MouthGesture &b)
		{
			return std::max({std::abs(a.jaw - b.jaw), std::abs(a.tongue - b.tongue), std::abs(a.height - b.height),
				std::abs(a.lips - b.lips), std::abs(a.larynx - b.larynx), std::abs(a.velum - b.velum), std::abs(a.ring - b.ring)}) < ARRIVED;
		}

		// The same air spread over a longer tube.
		AirwayModes stretched(AirwayModes modes, double stretch)
		{
			const double lower = 1.0 / stretch, thinner = std::sqrt(lower);
			for (int k = 0; k < modes.count; ++k)
			{
				modes.hz[k] *= lower;
				modes.decay[k] *= lower;
				modes.glottis[k] *= thinner;
				modes.velum[k] *= thinner;
				modes.radiated[k] *= thinner * lower;
			}
			return modes;
		}
	}

	AirwayShape Articulators::shape(const MouthGesture &g) const { return pressed ? Mouth::blowing(who, g) : Mouth::airway(who, g); }

	MouthGesture Articulators::opened(const MouthGesture &gesture, double wanted) const
	{
		const double willing = std::min(1.0, gesture.lips / PARTED);
		double guess = AirwayAcoustics::resonance(Mouth::airway(who, gesture), 0, own.hz[0]);
		if (guess >= wanted || willing <= 0.0)
			return gesture;
		MouthGesture wide = anatomy::WIDE_OPEN;
		wide.velum = gesture.velum;
		wide.ring = gesture.ring;
		double low = 0.0, high = 1.0;
		for (int i = 0; i < EAR_STEPS; ++i)
		{
			const double middle = 0.5 * (low + high);
			guess = AirwayAcoustics::resonance(Mouth::airway(who, gesture.towards(wide, middle)), 0, guess);
			(guess < wanted ? low : high) = middle;
		}
		return gesture.towards(wide, willing * high);
	}

	MouthGesture Articulators::focused(double harmonic, double ring) const
	{
		// The second resonance falls from i to u.
		auto front = anatomy::VOWEL_GESTURES[anatomy::VowelI], back = anatomy::VOWEL_GESTURES[anatomy::VowelU];
		front.ring = back.ring = ring;
		double low = 0.0, high = 1.0, guess = own.hz[1];
		for (int i = 0; i < EAR_STEPS; ++i)
		{
			const double middle = 0.5 * (low + high);
			guess = AirwayAcoustics::resonance(Mouth::airway(who, front.towards(back, middle)), 1, guess);
			(guess > harmonic ? low : high) = middle;
		}
		return front.towards(back, 0.5 * (low + high));
	}

	MouthGesture Articulators::asked(const BodyModuleParams &p, double note)
	{
		const bool tract = p.geom == GEOM_VOCAL_TRACT;
		// In front of any other body, an open mouth.
		const MouthGesture wanted = tract || pressed ? p.mouth : anatomy::VOWEL_GESTURES[anatomy::VowelE];
		const double harmonic = tract && p.vocal.style == vocal::Overtone ? std::clamp(p.harmonic, vocal::FIRST_PARTIAL, vocal::LAST_PARTIAL) : 0.0;
		const double stretch = tract ? p.size / vocal::TRACT_LENGTHS[who] : 1.0;
		if (wanted == knobs && note == askedNote && harmonic == askedHarmonic && stretch == lengthened)
			return target;
		knobs = wanted;
		askedNote = note;
		askedHarmonic = harmonic;
		lengthened = stretch;
		if (harmonic > 0.0)
		{
			target = focused(note * harmonic * stretch, wanted.ring);
			target.velum = wanted.velum;
		}
		else
			target = p.exciter == ExciterVoice ? opened(wanted, note * FIRST_OVER_NOTE * stretch) : wanted;
		return target;
	}

	void Articulators::solve(const BodyModuleParams &p)
	{
		AirwayAcoustics::follow(shape(now), own);
		heard = stretched(own, longNow);
		++count;
		velar = p.geom == GEOM_VOCAL_TRACT ? Mouth::velarOpening(who, now) : 0.0;
	}

	const AirwayModes &Articulators::place(const BodyModuleParams &p, double note)
	{
		const int person = std::clamp(p.singer, 0, SINGER_COUNT - 1);
		const bool other = person != who || pressed != p.pressesMouth();
		if (other)
		{
			who = person;
			pressed = p.pressesMouth();
			own = SingerAirways::get().rest(who, pressed);
			askedNote = 0.0; // nothing of the last one's holds
		}
		const MouthGesture goal = asked(p, note);
		if (other || goal != now || longNow != lengthened)
		{
			now = goal;
			longNow = lengthened;
			solve(p);
		}
		return heard;
	}

	const AirwayModes &Articulators::move(const BodyModuleParams &p, double note, double seconds)
	{
		if (who != std::clamp(p.singer, 0, SINGER_COUNT - 1) || pressed != p.pressesMouth())
			return place(p, note);
		const MouthGesture goal = asked(p, note);
		if (now == goal && longNow == lengthened)
			return heard;
		// Flesh is slow: its air is worked out again every millisecond or so.
		waited += seconds;
		if (waited < SOLVE_SECONDS)
			return heard;
		seconds = std::exchange(waited, 0.0);
		const double way = -std::expm1(-seconds / anatomy::ORGAN_SECONDS);
		now = arrived(now, goal) ? goal : now.towards(goal, way);
		longNow = std::abs(longNow / lengthened - 1.0) < ARRIVED ? lengthened
			: longNow * std::exp(std::clamp(way * std::log(lengthened / longNow), -anatomy::FASTEST_STRETCH * seconds, anatomy::FASTEST_STRETCH * seconds));
		solve(p);
		return heard;
	}

	AirwayModes Articulators::settled(const BodyModuleParams &p, double note)
	{
		Articulators mouth;
		return mouth.place(p, note);
	}
}
