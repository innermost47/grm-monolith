// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/SingerAirways.h"
#include <algorithm>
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
			valve[who] = 1e-4 * passages.area[AIRWAY_SECTIONS - 1];
			slim = 1.0 + passages.folded[AIRWAY_SECTIONS - 1];
			// Its second door is the nostrils, where a pressure pushes the air by what that air accelerates by for it.
			for (int i = 0; i < NASAL_SHAPES; ++i)
			{
				auto &modes = nasal[who][i];
				modes = AirwayAcoustics::solve(Mouth::nose(who, 1.0 - 0.5 * i / (NASAL_SHAPES - 1)), NASAL_MODES);
				for (int k = 0; k < NASAL_MODES; ++k)
					modes.velum[k] = modes.radiated[k] * 4.0 * PI / anatomy::AIR_DENSITY;
			}
			mouth[who] = AirwayAcoustics::solve(Mouth::airway(who, {}));
			blown[who] = AirwayAcoustics::solve(Mouth::blowing(who, {}));
		}
	}

	AirwayModes SingerAirways::nose(int singer, double narrowed) const
	{
		const double place = std::clamp(2.0 * (1.0 - narrowed), 0.0, 1.0) * (NASAL_SHAPES - 1);
		const int before = std::min(static_cast<int>(place), NASAL_SHAPES - 2);
		return nasal[singer][before].towards(nasal[singer][before + 1], place - before);
	}

	const SingerAirways &SingerAirways::get()
	{
		static const SingerAirways airways;
		return airways;
	}
}
