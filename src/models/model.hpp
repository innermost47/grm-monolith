// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "InstrumentContract.hpp"

namespace instrument
{
	constexpr int NUM_MODULES = 4;
	constexpr int MODES_PER_MODULE = 24;
	constexpr int MAX_VOICES = 8;

	enum ModuleGeom
	{
		GEOM_OFF = 0,
		GEOM_STRING,
		GEOM_BAR,
		GEOM_MEMBRANE,
		GEOM_DISC,
		GEOM_PLATE,
		GEOM_TUBE
	};

	struct LfoParams
	{
		int wave = 0;
		int target = 0;
		double rate = 2.0;
		double depth = 0.0;
	};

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

	struct CouplingMatrix
	{
		double c12 = 0.0;
		double c23 = 0.0;
		double c34 = 0.0;
		double c13 = 0.0;
	};

	struct Model
	{
		BodyModuleParams modules[NUM_MODULES];
		CouplingMatrix coupling;
		grmg::RoomConfig room;
		double masterLevel = 0.0;
		double masterAutoGain = 1.0;
	};
}