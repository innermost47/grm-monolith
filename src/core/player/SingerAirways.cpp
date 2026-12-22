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
			nasal[who] = AirwayAcoustics::solve(Mouth::nose(who), NASAL_MODES);
			mouth[who] = AirwayAcoustics::solve(Mouth::airway(who, {}));
		}
	}

	const SingerAirways &SingerAirways::get()
	{
		static const SingerAirways airways;
		return airways;
	}
}
