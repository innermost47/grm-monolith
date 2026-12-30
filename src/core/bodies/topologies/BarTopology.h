// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Free-free Euler-Bernoulli bar (marimba, xylophone, vibraphone, glockenspiel). Shape is the undercut that
	// tunes the overtones of mallet-instrument bars.
	class BarTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		ScalingLaw scaling() const override;

	private:
		static double beta(int n);
		static double modeShape(int n, double x);
		static double bendingFactor(const BodyModuleParams &params);
	};
}
