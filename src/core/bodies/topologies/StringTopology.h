// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Stiff string fixed at both ends (piano, harp, guitar, violin strings).
	class StringTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		ScalingLaw scaling() const override;
		static double bendingForce(double young, double diameter, double length);
		static double modalProperties(const BodyModuleParams &params, double f0, double &dispersion);

		static double contactShape(int harmonic, double position, double width, double scale = SQRT2);
		static double partial(double f0, double dispersion, int harmonic);
		static double shape(int harmonic, double position, double scale = SQRT2);
		static double linearDensity(const BodyModuleParams &params);
	};
}
