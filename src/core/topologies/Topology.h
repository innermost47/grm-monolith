// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BodyModuleParams.hpp"
#include "models/ModeBuffer.hpp"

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

		// False for bodies whose pitch comes from the exciter (a vocal tract only shapes formants).
		virtual bool followsNote() const { return true; }
	};
}
