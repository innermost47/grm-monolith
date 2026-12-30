// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldAnatomy.hpp"

namespace instrument
{
	// The build of one person: everything about a player that does not depend on what they play.
	struct Physique
	{
		double vitalCapacity;	// m^3, the air between the fullest and the emptiest lungs
		double strength[2];		// Pa, the hardest breath out with a tenth, then nine tenths of that air left
		double diaphragm;		// Pa, the hardest breath in, with empty lungs
		double mouthful;		// m^3, the most their mouth holds
		double windpipe;		// length of the airways under the glottis, against a man's
		double speechHz;		// where the voice asks for the least pressure
		FoldAnatomy folds, ventricular;
	};
}
