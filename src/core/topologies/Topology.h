// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BodyModuleParams.hpp"
#include "models/ModeBuffer.hpp"

namespace instrument
{
	// A vibrating body geometry: turns physical parameters into a set of raw modes.
	// Implementations are stateless and never allocate, so they are safe on the audio thread.
	class Topology
	{
	public:
		virtual ~Topology() = default;

		// Appends the unsorted raw modes of the body to `modes` and returns its modal mass.
		virtual double computeModes(const BodyModuleParams &params, double noteFreq, double effectiveScale, ModeBuffer &modes) const = 0;
	};
}
