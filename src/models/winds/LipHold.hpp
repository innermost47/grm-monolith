// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldAnatomy.hpp"

namespace instrument
{
	// A way of holding the lips on an instrument: the flesh that moves, in two halves, the inner one met first by the breath.
	struct LipHold
	{
		FoldAnatomy flesh;
		double inner;						// share of the inner half
		double damping, edgeDamping;		// of critical, inner and outer half
		double link;						// between the halves, over their mean spring
		double hardening;					// 1/m^2, cubic part of the springs
		double contact, contactDamping;		// of a spring, and of critical, added where they touch
		double channel;						// m, of air between them
		double firm, slackest, tightest;	// tension over the one the note alone would ask: at first, then how far the ear takes it
	};
}
