// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// Solves, with the GRM network, the body a keytracked module plays on every semitone: the body's law plays the
	// note exactly, the knobs are the body at its own pitch, and each dimension follows its instrument family
	// (Topology::scaling) within the family's measured spread. Where they cannot all hold, the network gives way
	// where the spread is widest. Solver thread only (allocates); throws when a note cannot be solved.
	class NoteMapSolver
	{
	public:
		static void solve(const Topology &topology, const BodyModuleParams &params, NoteMap &outMap);
		// The same, for a body whose matter has changed and not its weight: a thickness of the knob is that of one of `density`.
		static void regauge(const Topology &topology, const BodyModuleParams &params, double density, NoteMap &outMap);
	};
}
