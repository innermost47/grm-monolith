// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Simply supported rectangular Kirchhoff plate (soundboards, sheet metal, thunder sheets).
	// Shape sets the aspect ratio from square (0) to 1:3 (1).
	class PlateTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;

	private:
		static double aspect(const BodyModuleParams &params);
	};
}
