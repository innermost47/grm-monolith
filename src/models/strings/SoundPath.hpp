// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyResponse.hpp"

namespace instrument
{
	// How the motion of a string or of a body reaches the ear: taken on it, and through what its bridge pushes.
	struct SoundPath
	{
		double taken = 1.0;					// gain of what its pickup hears
		double sent = 0.0;					// gain of what the body under its bridge sends, for 1 Pa
		const BodyResponse *body = nullptr; // set wherever `sent` is not 0

		// Mean square of a partial: its amplitude where it is taken, and the force it puts on the bridge (N).
		double power(double hz, double amplitude, double push) const
		{
			const double own = taken * amplitude, through = sent > 0.0 ? sent * push * body->at(hz) : 0.0;
			return 0.5 * (own * own + through * through);
		}
	};
}
