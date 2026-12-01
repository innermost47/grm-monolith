// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One vibration mode before discretisation: frequency and modal amplitudes at the excitation and pickup points.
	struct RawMode
	{
		double f, at_e, at_p;
	};
}
