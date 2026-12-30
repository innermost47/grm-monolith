// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pads/PadEcho.h"

namespace { constexpr double SETTLE = 0.08, SPACING = 0.18; } // s: for the drum to be solved again, and between two strokes under a turning hand

void PadEcho::follow(int pad)
{
	followed = pad;
	own = kit.signature(pad);
	others = kit.signatureBut(pad);
	settling = 0.0;
}

void PadEcho::frame(double elapsed, bool heard)
{
	if (followed < 0)
		return;
	const auto now = kit.signature(followed), rest = kit.signatureBut(followed);
	const bool changed = std::exchange(own, now) != now, elsewhere = std::exchange(others, rest) != rest;
	since += elapsed;
	if (elsewhere || !heard)
		settling = 0.0;
	else if (changed && settling <= 0.0)
		settling = SETTLE;
	if (settling <= 0.0 || (settling -= elapsed) > 0.0)
		return;
	if (since < SPACING)
		settling = SPACING - since;
	else
	{
		onStrike(followed);
		since = 0.0;
	}
}
