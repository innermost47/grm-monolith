// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/mix/PanLaw.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	void PanLaw::gains(double pan, double &left, double &right)
	{
		double panClamped = std::clamp(pan, PARAM_PAN_MIN, PARAM_PAN_MAX);
		double angle = (panClamped + 1.0) * (PI * 0.25);
		left = std::cos(angle);
		right = std::sin(angle);
	}
}
