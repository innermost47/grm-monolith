// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Truncated cone closed at its narrow end (didgeridoo, horns, conical bores). Shape is the taper
	// (narrow over wide radius): 0 is almost a complete cone (all harmonics), 1 almost a cylinder (odd harmonics);
	// in between the overtones are inharmonic, as measured on didgeridoos. Thickness is the wide-end radius.
	class ConeTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		bool hasDoublets() const override { return false; }
		ScalingLaw scaling() const override;

	private:
		static double taper(const BodyModuleParams &params);
		static double apexRatio(const BodyModuleParams &params);
		static double root(int n, double apex);
	};
}
