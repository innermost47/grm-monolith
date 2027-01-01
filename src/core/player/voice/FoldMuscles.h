// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldAnatomy.hpp"
#include "models/winds/FoldMechanics.hpp"
#include "models/winds/FoldTissue.hpp"

namespace instrument
{
	// What the muscles of the larynx make of the folds: the cricothyroid stretches them, the thyroarytenoid shortens and
	// stiffens their body. Rules of Titze & Story, JASA 112, 2002, whose tissue curves they borrow.
	class FoldMuscles
	{
	public:
		static FoldMechanics hold(const FoldAnatomy &folds, double thyroarytenoid, double cricothyroid, const FoldTissue &tissue = {});
		// The balance a singer finds for a pitch: the cricothyroid rises with it as the body relaxes.
		static FoldMechanics reach(const FoldAnatomy &folds, double hz, const FoldTissue &tissue = {});
		// The ventricular folds: no muscle of their own to speak of, a soft cushion as heavy as it is large. The squeeze
		// of the larynx gives them the frequency.
		// Any soft cushion that rings there, lips too: `lower` is the share of its first half, and `link` ties the two, over
		// their mean spring.
		static FoldMechanics cushion(const FoldAnatomy &folds, double hz, double link, double lower = 0.5);
		static FoldMechanics ventricular(const FoldAnatomy &folds, double hz);
	};
}
