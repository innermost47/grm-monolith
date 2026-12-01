// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/DiscTopology.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double DiscTopology::computeModes(const BodyModuleParams &p, double noteFreq, double effectiveScale, ModeBuffer &modes) const
	{
		double h = p.thickness;
		double K = std::sqrt(p.young * h * h / (12.0 * p.density));
		double R = std::sqrt(2.0 * PI * K / noteFreq) * effectiveScale;
		double domeShift = p.shape_z * 800.0 / effectiveScale;

		for (int m_d = 0; m_d <= 5; ++m_d)
		{
			for (int n_c = 0; n_c <= 3; ++n_c)
			{
				if (m_d == 0 && n_c == 0)
					continue;
				double beta = (2.0 * n_c + m_d) * (1.0 + 0.08 * p.shape_x * m_d - 0.08 * p.shape_y * n_c);
				double f = std::sqrt(std::pow((beta * beta * PI / (2.0 * R * R)) * K, 2.0) + domeShift * domeShift);
				modes.push({f, SQRT2 * std::cos(m_d * PI * p.pos), SQRT2 * std::cos(m_d * PI * p.pickup)});
			}
		}
		return std::max(0.001, p.density * PI * R * R * h * 0.1);
	}
}
