// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>

namespace instrument
{
	class FinishedPeaks;

	// What was measured of a take as it is made now. dB and LUFS.
	struct TakeLevels
	{
		static constexpr double SILENCE = -120.0; // under that, nothing is heard
		bool known = false;
		double before = SILENCE, after = SILENCE, peak = SILENCE; // the whole of it, before its polish and after; its true peak
		double gain = 0.0;										  // that brings it there
		std::shared_ptr<const FinishedPeaks> shape;				  // how it looks then; none when that gain says it all
		bool drawn = false;										  // whether its shape was looked for: it is not kept with the take
	};
}
