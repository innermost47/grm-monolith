// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/LfoParams.hpp"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	struct BodyModuleParams
	{
		int geom = GEOM_OFF;
		int body = 0;
		double body_size = 1.0;
		double pitchOffset = 0.0;
		double shape_z = 0.0;
		double shape_x = 0.0;
		double shape_y = 0.0;
		double thickness = 0.001;
		double density = 7850.0;
		double young = 2e11;
		double loss = 1e-4;
		double tension = 80.0;
		double pos = 0.15;
		double pickup = 0.8;
		double outMix = 0.0;
		double pan = 0.0;
		double autoGain = 1.0;
		double strike_f = 3.0;
		double pluck_f = 5.0;
		double bow_f = 0.5;
		double blow_f = 0.5;
		double break_f = 2.0;

		LfoParams lfo;
	};
}
