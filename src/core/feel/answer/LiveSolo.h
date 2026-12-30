// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/answer/StrokeParts.h"
#include "models/feel/Exchange.hpp"
#include "models/feel/answer/LiveStroke.hpp"

namespace instrument
{
	// What a drummer plays alone when he answers: the rhythm that he has just heard, its accents on the strokes that carry, the rest on the
	// light ones. No ornament of his own: the question must be known again. Neither allocates nor waits.
	class LiveSolo
	{
	public:
		// The plan is in the quarters of the exchange.
		static void plan(const Exchange &asked, const StrokeParts &parts, double secondsPerQuarter, LivePlan &found);
	};
}
