// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::light
{
	// Light itself, before a screen encodes it: two lights shining on the same place add up.
	struct LinearColour
	{
		float r = 0.0f, g = 0.0f, b = 0.0f;
		LinearColour &operator+=(const LinearColour &o)
		{
			r += o.r;
			g += o.g;
			b += o.b;
			return *this;
		}
		LinearColour operator*(float k) const { return {r * k, g * k, b * k}; }
	};
}
