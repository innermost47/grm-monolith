// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/PetalCurve.h"
#include <algorithm>
#include <cmath>

namespace instrument::light
{
	namespace
	{
		constexpr float LOW = 0.8f;	 // spreads the light efforts, that would crowd at the mouth
		constexpr float FOLD = 0.6f; // the same for the levels of a sound, between their amplitude and their decibels
		constexpr int ROUND = 4;	 // points: nothing that grows has a corner
		constexpr float THERE = 0.0005f;
	}

	float PetalCurve::heightOf(float effort) { return std::pow(std::clamp(effort, 0.0f, 1.0f), LOW); }
	float PetalCurve::placeOf(float amplitude) { return std::pow(std::clamp(amplitude, 0.0f, 1.0f), FOLD); }

	template <typename Effort> PetalCurve PetalCurve::of(Effort effort)
	{
		std::array<float, POINTS> raw{};
		for (int i = 0; i < POINTS; ++i)
			raw[static_cast<std::size_t>(i)] = heightOf(static_cast<float>(effort(static_cast<double>(i) / (POINTS - 1))));
		PetalCurve curve;
		for (int i = 0; i < POINTS; ++i)
		{
			float sum = 0.0f, weight = 0.0f;
			for (int k = -ROUND; k <= ROUND; ++k)
			{
				const int from = i + k, at = from >= POINTS ? 2 * (POINTS - 1) - from : std::max(0, from); // its other side is its mirror
				const float share = 1.0f - static_cast<float>(std::abs(k)) / (ROUND + 1);
				sum += share * raw[static_cast<std::size_t>(at)];
				weight += share;
			}
			curve.heights[static_cast<std::size_t>(i)] = sum / weight;
		}
		return curve;
	}

	PetalCurve PetalCurve::heard(const FeelInput &input, float tint)
	{
		return of([&](double place) { return input.effort(std::pow(static_cast<float>(place), 1.0f / FOLD), tint); });
	}

	PetalCurve PetalCurve::carried(const FeelRange &range)
	{
		return of([&](double place) { return FeelRange::effort(range.at((2.0 * place - 1.0) * feel::LIFT)); });
	}

	float PetalCurve::at(float place) const
	{
		const float x = std::clamp(place, 0.0f, 1.0f) * (POINTS - 1);
		const auto i = static_cast<std::size_t>(std::min(static_cast<int>(x), POINTS - 2));
		return heights[i] + (x - static_cast<float>(i)) * (heights[i + 1] - heights[i]);
	}

	bool PetalCurve::approach(const PetalCurve &wanted, float share)
	{
		if (heights == wanted.heights)
			return false;
		float furthest = 0.0f;
		for (std::size_t i = 0; i < heights.size(); ++i)
		{
			heights[i] += share * (wanted.heights[i] - heights[i]);
			furthest = std::max(furthest, std::abs(wanted.heights[i] - heights[i]));
		}
		if (furthest < THERE)
			heights = wanted.heights;
		return true;
	}
}
