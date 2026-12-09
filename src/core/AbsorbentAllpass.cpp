// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AbsorbentAllpass.h"

namespace instrument
{
	double AbsorbentAllpass::process(double x, double length, double gain, const LineLoss &loss)
	{
		const double delayed = delay.read(length, loss);
		const double fed = x + gain * delayed;
		delay.write(fed);
		return delayed - gain * fed;
	}
}
