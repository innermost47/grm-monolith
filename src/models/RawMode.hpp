// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One vibration mode before discretisation: frequency, modal amplitudes at the excitation and pickup
	// points, and an extra decay rate (1/s) for losses the topology models itself (walls, formant bandwidth).
	struct RawMode
	{
		double f = 0.0;
		double at_e = 0.0;
		double at_p = 0.0;
		double extraDecay = 0.0;
	};
}
