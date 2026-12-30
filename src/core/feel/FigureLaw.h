// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	// What the place of a figure asks of whoever plays round it.
	class FigureLaw
	{
	public:
		// From the force of that place: 1 on the strongest accent, 0 for what fills, below 0 where he leaves room.
		static double pull(float force)
		{
			return force <= 0.0f ? mirror::ABSENT : std::max(mirror::ABSENT, (force - mirror::ACCENT) / (1.0 - mirror::ACCENT));
		}
		static double rank(double pull) { return pull > 0.0 ? -mirror::SOONER * pull : mirror::LATER * pull / mirror::ABSENT; } // to add to it
		static double odds(double pull) { return pull > 0.0 ? mirror::LEANS * pull : -mirror::YIELDS * pull / mirror::ABSENT; }
		// An added stroke that falls with him is no ghost any more.
		static double firm(double force, double pull, double share) { return pull > 0.0 ? force + std::min(1.0, share) * pull * std::max(0.0, mirror::WITH_HIM - force) : force; }
	};
}
