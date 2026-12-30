// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/LogosLine.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"

namespace instrument::light
{
	namespace
	{
		constexpr double TURN = 2.0 * PI;
		constexpr float VALLEY = 0.932f, LEAST = 0.016f, PUSH = 0.034f; // where two petals meet; a scallop asleep, and what a full petal adds
		constexpr double NEAR = 9.0;									 // how little a petal pushes the scallop of another
		constexpr double SOFT = 0.02;									 // rounds the valleys
		constexpr double BROAD = 0.016;									 // of a turn: a stroke
		constexpr float LIGHTEST = 0.45f;							 // of the broadest: a stroke that is barely heard is seen
		constexpr double FADING = 0.55, GONE = 1.0;						 // of a bar
		constexpr double RESTING = 2.0;									 // s: the bar of who plays while the song is at rest
		constexpr std::size_t MOST = 96;
		constexpr float SEEN = 0.001f;
		constexpr double CONTRAST = 12.0, FIRST = 0.05; // where two strokes meet, the firmer gives its colour, and between equals always the same one
	}

	float LogosLine::angleOf(int petal) { return (static_cast<float>(petal) + 0.5f) / PETALS; }

	LogosLine::LogosLine()
	{
		strokes.reserve(MOST);
		for (int i = 0; i < SLICES; ++i)
		{
			const double angle = TURN * i / SLICES;
			float all = 0.0f;
			auto &near = nearness[static_cast<std::size_t>(i)];
			for (int p = 0; p < PETALS; ++p)
				all += near[static_cast<std::size_t>(p)] = static_cast<float>(std::exp(NEAR * (std::cos(angle - TURN * angleOf(p)) - 1.0)));
			for (auto &one : near)
				one /= all;
			const double wave = std::cos(0.5 * PETALS * (angle - TURN * angleOf(0)));
			const double least = std::sqrt(SOFT), most = std::sqrt(1.0 + SOFT);
			scallop[static_cast<std::size_t>(i)] = static_cast<float>((std::sqrt(wave * wave + SOFT) - least) / (most - least));
		}
		bend(bent);
	}

	void LogosLine::strike(int petal, float strength)
	{
		if (strokes.size() == MOST)
			strokes.erase(strokes.begin());
		strokes.push_back({now.value_or(0.0), 0.0, std::clamp(strength, 0.0f, 1.0f), petal});
		fresh = true;
	}

	void LogosLine::swell(int petal, float strength)
	{
		const auto last = std::find_if(strokes.rbegin(), strokes.rend(), [petal](const Stroke &one) { return one.petal == petal; });
		if (last == strokes.rend() || last->strength >= strength)
			return;
		last->strength = std::min(1.0f, strength);
		fresh = true;
	}

	void LogosLine::bend(const std::array<float, PETALS> &heights)
	{
		bent = heights;
		for (std::size_t i = 0; i < line.size(); ++i)
		{
			float pushed = 0.0f;
			for (std::size_t p = 0; p < heights.size(); ++p)
				pushed += nearness[i][p] * heights[p];
			line[i].reach = VALLEY + (LEAST + PUSH * pushed) * scallop[i];
		}
	}

	void LogosLine::ink(double bar)
	{
		for (auto &point : line)
			point.half = point.ink = point.red = point.green = point.blue = 0.0f;
		std::array<float, SLICES> shares{};
		const int reach = static_cast<int>(3.0 * BROAD * SLICES);
		for (const auto &stroke : strokes)
		{
			const double old = stroke.age / (FADING * bar);
			const float left = (LIGHTEST + (1.0f - LIGHTEST) * stroke.strength) * static_cast<float>(std::exp(-old * old));
			const int middle = static_cast<int>(std::lround(stroke.at * SLICES));
			for (int k = -reach; k <= reach; ++k)
			{
				const double off = static_cast<double>(k) / SLICES;
				if (now && stroke.age < 0.5 * bar && off > stroke.age / bar) // the pen has not been there yet
					break;
				const auto i = static_cast<std::size_t>(((middle + k) % SLICES + SLICES) % SLICES);
				const float here = left * static_cast<float>(std::exp(-(off / BROAD) * (off / BROAD)));
				auto &point = line[i];
				point.half = std::min(1.0f, std::max(point.half, here));
				point.ink = std::max(point.ink, static_cast<float>(std::min(1.0, 2.5 * here)));
				const float share = static_cast<float>(std::pow(here * (1.0 + FIRST * stroke.petal), CONTRAST));
				const auto &colour = colours[static_cast<std::size_t>(stroke.petal)];
				point.red += share * colour[0];
				point.green += share * colour[1];
				point.blue += share * colour[2];
				shares[i] += share;
			}
		}
		for (std::size_t i = 0; i < line.size(); ++i)
		{
			if (shares[i] <= 0.0f)
			{
				line[i].ink = 0.0f;
				continue;
			}
			line[i].red /= shares[i];
			line[i].green /= shares[i];
			line[i].blue /= shares[i];
		}
	}

	bool LogosLine::advance(std::optional<double> place, double barSeconds, const std::array<float, PETALS> &heights, double elapsed)
	{
		const double bar = place && barSeconds > 0.0 ? barSeconds : RESTING;
		bool moved = std::exchange(fresh, false) || place != now || !strokes.empty();
		now = place;
		for (auto &stroke : strokes)
			stroke.age += elapsed;
		strokes.erase(std::remove_if(strokes.begin(), strokes.end(), [bar](const Stroke &one) { return one.age > GONE * bar; }), strokes.end());
		if (moved)
			ink(bar);
		for (std::size_t p = 0; p < heights.size(); ++p)
			if (std::abs(heights[p] - bent[p]) > SEEN)
			{
				bend(heights);
				return true;
			}
		return moved;
	}
}
