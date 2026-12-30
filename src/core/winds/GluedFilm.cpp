// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/GluedFilm.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	void GluedFilm::land(double wanted)
	{
		goal = wanted;
		if (wanted > 0.0 || !membrane.enabled())
			at = lead = wanted;
	}

	void GluedFilm::aim(double wanted)
	{
		goal = wanted;
		if (goal > 0.0 && !membrane.enabled()) // there was none: it is glued where it is wanted
			at = lead = goal;
	}

	bool GluedFilm::advance(double seconds)
	{
		const double before = at;
		if (goal > 0.0 && (at != goal || lead != goal))
		{
			const double pace = 1.0 - std::exp(-seconds / flutes::FILM_GLIDE);
			for (auto [here, there] : {std::pair{&lead, goal}, std::pair{&at, lead}})
				*here = std::abs(there - *here) < flutes::FILM_ARRIVED ? there : *here + pace * (there - *here);
		}
		if (goal <= 0.0 || !glued)
		{
			glued = false;
			if (share <= 0.0 && membrane.enabled())
				membrane.reset();
			if (!membrane.enabled())
				at = lead = goal;
		}
		return at != before;
	}

	void GluedFilm::tune(double radius, double frequency, double loud, double sampleRate)
	{
		membrane.tune(radius, frequency, loud, sampleRate);
		glued = goal > 0.0;
		step = 1.0 / (flutes::FILM_FADE * sampleRate);
		if (fresh)
			share = glued ? 1.0 : 0.0;
		fresh = false;
	}

	double GluedFilm::tick(double air)
	{
		share = glued ? std::min(1.0, share + step) : std::max(0.0, share - step);
		return share * share * (3.0 - 2.0 * share) * membrane.tick(air);
	}

	void GluedFilm::reset()
	{
		membrane.reset();
		share = 0.0;
		glued = false;
		fresh = true;
	}
}
