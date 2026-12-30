// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/PlateMechanics.h"
#include <cmath>

namespace instrument
{
	namespace
	{
		double rigidity(const BodyModuleParams &p)
		{
			const double h = p.thickness;
			return p.young * h * h * h / (12.0 * (1.0 - p.poisson * p.poisson));
		}
	}

	double PlateMechanics::flexuralFactor(const BodyModuleParams &p)
	{
		return std::sqrt(rigidity(p) / (p.density * p.thickness));
	}

	double PlateMechanics::pointImpedance(const BodyModuleParams &p)
	{
		return 8.0 * std::sqrt(rigidity(p) * p.density * p.thickness);
	}
}
