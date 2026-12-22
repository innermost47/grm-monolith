// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/SingerAirways.h"
#include "core/player/AirwayAcoustics.h"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/Physiques.hpp"

namespace instrument
{
	namespace
	{
		using namespace anatomy;

		AirwayShape bronchi(double scale)
		{
			double total = 0.0;
			for (const auto &tube : AIRWAYS)
				total += tube.length;
			AirwayShape shape;
			shape.step = total / AIRWAY_SECTIONS;
			int generation = 0;
			double end = AIRWAYS[0].length;
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				while ((i + 0.5) * shape.step > end)
					end += AIRWAYS[++generation].length;
				shape.area[i] = AIRWAYS[generation].area * scale * scale;
			}
			shape.step *= scale;
			return shape;
		}
	}

	SingerAirways::SingerAirways()
	{
		for (int who = 0; who < SINGER_COUNT; ++who)
		{
			below[who] = AirwayAcoustics::solve(bronchi(physique::PEOPLE[who].windpipe), LUNG_MODES);
			const auto passages = Mouth::nose(who);
			nasal[who] = AirwayAcoustics::solve(passages, NASAL_MODES);
			valve[who] = 1e-4 * passages.area[AIRWAY_SECTIONS - 1];
			slim = 1.0 + passages.folded[AIRWAY_SECTIONS - 1];
			// Its second door is the nostrils, where a pressure pushes the air by what that air accelerates by for it.
			for (int k = 0; k < NASAL_MODES; ++k)
				nasal[who].velum[k] = nasal[who].radiated[k] * 4.0 * PI / anatomy::AIR_DENSITY;
			mouth[who] = AirwayAcoustics::solve(Mouth::airway(who, {}));
		}
	}

	const SingerAirways &SingerAirways::get()
	{
		static const SingerAirways airways;
		return airways;
	}
}
