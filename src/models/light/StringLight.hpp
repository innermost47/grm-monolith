// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What one string of a module sounds.
	struct StringLight
	{
		float power = 0.0f, loudest = 0.0f; // mean square, like that of a pitch, and the most a single voice gives it
		float speaking = 1.0f;				// the share of its length that sounds, from its bridge to the finger

		void add(double heard, double share)
		{
			const auto sent = static_cast<float>(heard);
			power += sent;
			if (sent <= loudest)
				return;
			loudest = sent;
			speaking = static_cast<float>(share);
		}
	};
}
