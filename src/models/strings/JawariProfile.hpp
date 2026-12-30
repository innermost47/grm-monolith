// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/strings/bridge/StringBridgeConstants.hpp"

namespace instrument
{
	struct JawariProfile
	{
		double tangent = 0.0; // m from the base's left edge
		double distance[bridge::CONTACTS]{}; // m from the fixed end
		double threadPosition = 0.0, threadLift = 0.0; // m, loaded height above the local surface
		double spring = 0.0, damping = 0.0; // N/m, kg/s
		double gap[bridge::CONTACTS]{}; // m below the resting wire

		// The curve as a string so many times shorter meets it. A maker files it to sound the same all the way up the frets
		// (docs/STRING-BODIES.md): each parda sends its string off further forward, where the curve bends as many times more,
		// with as many times less of it ahead.
		JawariProfile upNeck(double shorter) const
		{
			JawariProfile out = *this;
			const double start = threadPosition > 0.0 ? bridge::BRIDGE_CENTRE : 0.0;
			for (int i = 0; i < bridge::CONTACTS; ++i)
			{
				out.distance[i] = start + (distance[i] - start) / shorter;
				out.gap[i] = gap[i] / shorter;
			}
			return out;
		}
	};
}
