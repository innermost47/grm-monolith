// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Truncated cone closed at its narrow end (didgeridoo, horns, conical bores). Shape is the taper
	// (narrow over wide radius): 0 is almost a complete cone (all harmonics), 1 almost a cylinder (odd harmonics);
	// in between the overtones are inharmonic, as measured on didgeridoos. Thickness is the wide-end radius.
	// A reed instrument is harmonic whatever its taper: the air of its mouthpiece, or of its staple, stands for the tip that was cut.
	class ConeTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		bool hasDoublets() const override { return false; }
		ScalingLaw scaling() const override;

		static double taper(const BodyModuleParams &params);
		static double shapeOf(double taper); // the knob that asks for it

	private:
		static double completeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes);
		static double apexRatio(const BodyModuleParams &params);
		static double root(int n, double apex);
	};
}
