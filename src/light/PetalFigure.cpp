// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/PetalFigure.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/Bessel.h"
#include "light/StrongModes.h"

namespace instrument::light
{
	namespace
	{
		constexpr std::size_t MODES = 6;
		constexpr double FOOT = 0.3, TIP = 0.96;		 // of the disc that sounds: what a petal covers of it
		constexpr double ACROSS = 15.0, BEND = 0.6;		 // waves from the centre to the rim for the lowest mode, and how they tighten with pitch
		constexpr double OUTWARDS = 0.55, FINENESS = 0.35; // what a mode with more branches gains
		constexpr int BRANCHES = 5, FOLDS = 4, POINTS = 72;
		constexpr double PACE = 0.32; // turns per second of the lowest mode; the others by the root of their pitch
		constexpr float SWINGING = 0.85f, EASE = 0.09f; // of a mode that sounds as bright as it gets; s
		constexpr float QUIET = 0.004f;
		constexpr double TURN = 2.0 * PI;
	}

	PetalFigure::PetalFigure() : PetalFigure(std::vector<StrongMode>{{1.0, 1.0, 0}, {2.0, 0.6, 0}, {3.0, 0.4, 0}}) {}

	PetalFigure::PetalFigure(const std::array<float, PITCHES> &body)
	{
		const auto modes = StrongModes::of(body, MODES);
		*this = modes.empty() ? PetalFigure() : PetalFigure(modes);
	}

	PetalFigure::PetalFigure(const std::vector<StrongMode> &modes)
	{
		for (std::size_t i = 0; i < modes.size(); ++i)
		{
			const int folds = i == 0 ? 0 : static_cast<int>(i) % FOLDS + 1, n = BRANCHES * folds;
			const double waves = ACROSS * std::pow(modes[i].ratio, BEND) + OUTWARDS * n, weight = modes[i].level * (1.0 + FINENESS * std::sqrt(n));
			Swing swing{{}, PACE * std::sqrt(modes[i].ratio), 0.0, 0.0f, modes[i].pitch};
			for (int h = 0; h < HEIGHTS; ++h)
			{
				const double wave = weight * Bessel::firstKind(n, waves * std::abs(FOOT + (TIP - FOOT) * (LOWEST + (HIGHEST - LOWEST) * h / (HEIGHTS - 1.0))), POINTS);
				for (int s = 0; s < SIDES; ++s)
					swing.shape[static_cast<std::size_t>(h * SIDES + s)] = static_cast<float>(wave * std::cos(PI * folds * s / (SIDES - 1.0)));
			}
			swings.push_back(swing);
		}
		draw();
		float most = 0.0f;
		for (const float one : moves)
			most = std::max(most, std::abs(one));
		for (auto &swing : swings)
			for (auto &one : swing.shape)
				one /= std::max(most, 1.0e-6f);
		draw();
		still = moves;
	}

	void PetalFigure::draw()
	{
		moves.fill(0.0f);
		for (const auto &swing : swings)
		{
			const float now = 1.0f - SWINGING * swing.level * static_cast<float>(0.5 - 0.5 * std::cos(TURN * swing.phase));
			for (std::size_t i = 0; i < moves.size(); ++i)
				moves[i] += now * swing.shape[i];
		}
	}

	template <typename Level> bool PetalFigure::advance(Level level, double elapsed)
	{
		bool moved = false;
		const float share = 1.0f - std::exp(-static_cast<float>(elapsed) / EASE);
		for (auto &swing : swings)
		{
			const float heard = level(swing.pitch), was = swing.level;
			swing.level += share * (heard - was);
			if (swing.level < QUIET && heard < QUIET)
				swing.level = 0.0f;
			if (swing.level == 0.0f && was == 0.0f)
				continue;
			swing.phase = std::fmod(swing.phase + elapsed * swing.pace, 1.0);
			moved = true;
		}
		if (moved)
			draw();
		return moved;
	}

	bool PetalFigure::sound(const std::array<float, PITCHES> &level, double elapsed)
	{
		return advance([&](int pitch)
		{
			float most = 0.0f; // a note is not always tuned as its body rests
			for (int p = std::max(0, pitch - 1); p <= std::min(PITCHES - 1, pitch + 1); ++p)
				most = std::max(most, level[static_cast<std::size_t>(p)]);
			return most;
		}, elapsed);
	}

	bool PetalFigure::sound(float level, double elapsed)
	{
		return advance([level](int) { return level; }, elapsed);
	}
}
