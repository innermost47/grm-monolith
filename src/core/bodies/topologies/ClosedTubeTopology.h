// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Cylindrical air column closed at the mouthpiece and open at the far end (clarinet, stopped pipe, panpipe).
	// Thickness is the bore radius.
	class ClosedTubeTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		bool hasDoublets() const override { return false; }
		ScalingLaw scaling() const override;
	};
}
