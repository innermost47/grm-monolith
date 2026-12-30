// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/engine/ModeBuffer.hpp"
#include "models/bodies/ScalingLaw.hpp"

namespace instrument
{
	// A vibrating body: the single owner of its physical laws. The GRM network uses fundamental() and
	// impedance() as relations; the audio thread uses computeModes() for every note.
	// Implementations are stateless and never allocate.
	class Topology
	{
	public:
		virtual ~Topology() = default;

		// Fundamental (Hz) of the body at its own size.
		virtual double fundamental(const BodyModuleParams &params) const = 0;

		// Drive-point (or characteristic) impedance of the body at its own size, in N.s/m.
		virtual double impedance(const BodyModuleParams &params) const = 0;

		// Appends the body's raw modes when it sounds the fundamental f0 (Hz) and returns its modal mass (kg).
		virtual double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const = 0;

		// Area (m^2) the body pushes air with as a piston when it sounds f0, the surface its modes' mean shapes
		// (RawMode::at_v) are taken over; 0 for bodies that do not.
		virtual double surfaceArea(const BodyModuleParams &, double) const { return 0.0; }

		// False for bodies whose pitch comes from the exciter (a vocal tract only shapes formants).
		virtual bool followsNote() const { return true; }

		// False for bodies without degenerate mode pairs to beat (a column of air carries plane waves along one
		// axis): the Beating knob, which splits every mode into a doublet, means nothing for them.
		virtual bool hasDoublets() const { return true; }

		// How the body's instrument family changes it from note to note (see CoreConstants, family scaling).
		// By default only the size follows the note: the family's practice has not been measured.
		virtual ScalingLaw scaling() const { return {}; }
	};
}
