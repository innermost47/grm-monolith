// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayShape.hpp"

namespace instrument
{
	// The air of a mouth, slice after slice from the folds to the lips, and the flesh around each. Flows cross from slice i - 1 to slice i.
	// Four more than there are slices: they are worked out four at a time, and the last flow, that of the lips, has its own law.
	struct MouthSlices
	{
		static constexpr int COUNT = AIRWAY_SECTIONS, ROOM = COUNT + 4;
		static_assert(COUNT % 4 == 0);
		double area[ROOM] = {}, narrow[ROOM] = {};					 // m^2, and one over it
		double goal[ROOM] = {}, toward[ROOM] = {}, growth[ROOM] = {}; // where the walls are asked to be, what one sample adds to that, how fast they go
		double pressure[ROOM] = {}, flow[ROOM] = {}, slow[ROOM] = {}; // Pa, m^3/s, and the flow as the slow part of the friction knows it
		double opposed[ROOM] = {};									 // Pa.s/m^3, all that held a flow back as it crossed
		double drive[ROOM] = {};									 // Pa, what else pushes there: the noise of a jet
		double wall[ROOM] = {}, moved[ROOM] = {}, given[ROOM] = {};	 // m/s, m: how the flesh yields; m^3/s, what it takes
	};

	// What does not move: all that depends on its shape is known beforehand. The nose, then, from POCKETS on, the pockets beside the larynx.
	struct StillSlices
	{
		static constexpr int COUNT = 22, POCKETS = 24, LANES = POCKETS + AirwayPockets::PARTS, ROOM = LANES + 4; // COUNT: of the nose
		static_assert(POCKETS % 4 == 0 && LANES % 4 == 0);
		double inertia[ROOM] = {}, still[ROOM] = {}, shed[ROOM] = {}, jet[ROOM] = {}, spring[ROOM] = {};
		double pressure[ROOM] = {}, flow[ROOM] = {}, slow[ROOM] = {};
		double skin[AirwayPockets::PARTS] = {}, wall[AirwayPockets::PARTS] = {}, moved[AirwayPockets::PARTS] = {}; // m^2, m/s, m: the flesh of the pockets
	};

	// What one sample of a mouth is worked out with.
	struct MouthStep
	{
		double inertia, laminar, friction, shedding, jet, lag; // of what crosses between two slices
		double spring, around, length, heaped;				   // of what each holds
		double dt, soft, sliding;							   // sliding: 1 on the way from one order to the next, 0 there
		double yields = 1.0;								   // how much softer the walls are than a relaxed cheek
	};
	struct MouthSums { double given, growth, area; }; // over all the slices
}
