// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/topologies/Topology.h"

namespace instrument
{
	class MembraneTopology final : public Topology
	{
	public:
		double computeModes(const BodyModuleParams &params, double noteFreq, double effectiveScale, ModeBuffer &modes) const override;
	};
}
