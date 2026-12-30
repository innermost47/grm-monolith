// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/recording/TakeLevels.hpp"
#include "models/recording/TakePolish.hpp"

namespace instrument
{
	// What the last stage of a take does to it.
	struct FinishSettings
	{
		double compress = 0.0; // 0..1
		double level = -20.0;  // LUFS, of the take: what is strong and what is soft is said from there
		double gain = 0.0;	   // dB
		double ceiling = 0.0;  // dB, of the true peak

		bool isNone() const { return compress <= 0.0 && gain == 0.0 && ceiling >= 0.0; }
		static constexpr double OPEN = 200.0;	// a ceiling that nothing reaches
		static constexpr double CEILING = -1.0; // room for what a compressed file adds when it is read
		static FinishSettings of(const TakePolish &polish, const TakeLevels &levels)
		{
			if (polish.isNone())
				return {};
			return {polish.compress, levels.before > TakeLevels::SILENCE ? levels.before : -20.0, levels.gain, CEILING};
		}
	};
}
