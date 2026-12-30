// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Free circular plate curving into a church bell: shape 0 is a flat disc (cymbal, gong, plate bell),
	// shape 1 has the partials of a tuned minor-third church bell.
	class BellTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		ScalingLaw scaling() const override;
	};
}
