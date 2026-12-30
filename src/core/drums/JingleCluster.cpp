// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/JingleCluster.h"
#include "core/drums/JingleConstants.hpp"

namespace instrument
{
	namespace
	{
		// Bells laid over their range in a fixed, uneven order: the golden ratio never repeats an interval.
		constexpr double GOLDEN = 0.6180339887498949;

		double unevenly(int bell, int partial)
		{
			const double turn = (bell + 1) * GOLDEN + partial * GOLDEN * GOLDEN;
			return 2.0 * (turn - static_cast<int>(turn)) - 1.0;
		}
	}

	const JingleSet *JingleCluster::of(int jingles)
	{
		return jingles > JingleNone && jingles < JingleCount ? &instrument::jingles::SETS[jingles] : nullptr;
	}

	void JingleCluster::write(const JingleSet &set, double f0, ModeBuffer &out)
	{
		for (int partial = 0; partial < JingleSet::PARTIALS && set.ratios[partial] > 0.0; ++partial)
			for (int bell = 0; bell < set.bells; ++bell)
			{
				RawMode mode;
				mode.f = f0 * set.ratios[partial] * (1.0 + set.spread * unevenly(bell, partial));
				mode.at_e = set.gains[partial];
				mode.at_p = 1.0;
				mode.group = bell;
				out.push(mode);
			}
	}
}
