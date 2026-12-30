// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/feel/FeelInput.hpp"
#include "models/feel/FeelRange.hpp"

namespace instrument::light
{
	// The outline of a petal: a response folded round its axis. From its edge to its axis, what comes in, from the least to the most;
	// outwards, what becomes of it. So what shapes the answer shapes the petal.
	class PetalCurve
	{
	public:
		static constexpr int POINTS = 129;

		PetalCurve() = default;
		static PetalCurve heard(const FeelInput &input, float tint); // of an audio input: from its level to an effort
		static PetalCurve carried(const FeelRange &range);			 // of a module: from the energy to what becomes of its strokes

		static float heightOf(float effort);   // 0 at the mouth, 1 at the rim
		static float placeOf(float amplitude); // of an input: 0 at the edge, 1 on the axis
		float at(float place) const;		   // a height
		// Towards another, by that share of the way. False once it is there.
		bool approach(const PetalCurve &wanted, float share);
		bool operator==(const PetalCurve &other) const { return heights == other.heights; }

	private:
		template <typename Effort> static PetalCurve of(Effort effort);
		std::array<float, POINTS> heights{};
	};
}
