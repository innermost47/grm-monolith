// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/winds/FluteSpec.hpp"
#include "models/bodies/ScalingLaw.hpp"

namespace instrument
{
	// The flute a module is, if any: a tube blown by a jet with one chosen from the list.
	class Flutes
	{
	public:
		static const FluteSpec *of(int geom, int exciter, int flute); // nullptr for an organ pipe or another body
		static const FluteSpec *of(const BodyModuleParams &params) { return of(params.geom, params.exciter, params.flute); }
		// One pipe for each note, side by side: a breath cannot slide from one to the next.
		static bool separatePipes(const BodyModuleParams &params) { return params.flute == FlutePan && of(params) != nullptr; }
		// Length of the pipe with every hole closed (m).
		static double length(const FluteSpec &spec);
		// Finger holes shorten one pipe: the bore stays, only the length plays the note.
		static ScalingLaw scaling(const FluteSpec &spec, ScalingLaw law);
	};
}
