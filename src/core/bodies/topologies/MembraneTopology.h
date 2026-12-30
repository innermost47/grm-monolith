// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Circular membrane under uniform tension (drum heads). Shape morphs from the dense membrane (Weyl's law,
	// the deep 0.1 sound) through the exact ideal membrane (0.5) to the air-loaded kettledrum (1).
	class MembraneTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		ScalingLaw scaling() const override;
		double surfaceArea(const BodyModuleParams &params, double f0) const override;

	private:
		static double waveSpeed(const BodyModuleParams &params);
		// Radius (m) of the membrane sounding f0.
		static double radius(const BodyModuleParams &params, double f0);
	};
}
