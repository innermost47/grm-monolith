// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/FigureHold.h"
#include <algorithm>
#include "core/feel/FigureEar.h"
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	void FigureHold::turn(const HeardFigure &heard, int whose, double agreement)
	{
		if (from != NOBODY)
		{
			silent = agreement < 0.0 ? silent + 1 : 0;
			if (agreement >= 0.0)
				trust += mirror::LEARNING * (agreement - trust);
			if (silent > mirror::STAYS)
				whole -= 1.0 / mirror::FADES;
			if (trust < mirror::LEAVES)
				whole -= mirror::LETS_GO;
		}
		const bool insists = heard.cycles >= mirror::CYCLES && heard.sure >= mirror::ENTER && heard.bars >= (from == NOBODY ? mirror::FIRST_BARS : mirror::OTHER_BARS);
		if (whose != NOBODY && insists)
		{
			if (from == NOBODY || FigureEar::alike(heard.figure, held) < mirror::SETTLED)
			{
				held = heard.figure;
				++name;
			}
			from = whose;
			whole = trust = 1.0;
			silent = 0;
		}
		else if (from != NOBODY && whole <= 1.0e-6)
			reset();
	}
}
