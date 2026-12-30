// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/TableRipple.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>
#include <JuceHeader.h>

namespace instrument::light
{
	namespace
	{
		constexpr int SIDE = TableRelief::SIDE, PARTIALS = 6; // the loudest ones
		constexpr float CREST = 2.5f;						  // from the mean height of a swinging table to its highest points
		constexpr double PACE = 0.04;						  // turns per second for the square root of 1 Hz
	}

	void TableRipple::follow(const TableFigure *figure, const LightBoard::Module &light, double time)
	{
		auto &height = now.height;
		height.clear();
		if (figure == nullptr || figure->modes.empty() || light.loudness <= 0.0f)
			return;
		std::array<int, PITCHES> order;
		for (int p = 0; p < PITCHES; ++p)
			order[static_cast<std::size_t>(p)] = p;
		const auto level = [&light](int p) { return light.level[static_cast<std::size_t>(p)]; };
		std::partial_sort(order.begin(), order.begin() + PARTIALS, order.end(), [&level](int a, int b) { return level(a) > level(b); });

		// What each mode is at now, all partials together. A partial between two modes moves both.
		std::vector<float> swing(figure->modes.size(), 0.0f);
		for (int i = 0; i < PARTIALS && level(order[static_cast<std::size_t>(i)]) > 0.0f; ++i)
		{
			const int p = order[static_cast<std::size_t>(i)];
			const double hz = light.hz[static_cast<std::size_t>(p)];
			const auto turn = std::polar(1.0, std::fmod(PACE * std::sqrt(hz) * time, 1.0) * juce::MathConstants<double>::twoPi);
			std::vector<std::complex<double>> parts;
			double whole = 0.0;
			for (const auto &mode : figure->modes)
			{
				parts.push_back(static_cast<double>(mode.port) / std::complex<double>(mode.hz * mode.hz - hz * hz, hz * mode.width));
				whole += std::norm(parts.back());
			}
			const double loud = level(p) * level(p) / std::sqrt(whole + 1e-30);
			for (std::size_t k = 0; k < swing.size(); ++k)
				swing[k] += static_cast<float>(loud * (parts[k] * turn).real());
		}

		height.assign(SIDE * SIDE, 0.0f);
		float power = 0.0f; // of the shapes themselves, the same for every mode of a table
		for (const float v : figure->modes.front().shape)
			power += v * v;
		const float scale = 1.0f / (CREST * std::sqrt(power / (SIDE * SIDE)) + 1e-9f);
		for (std::size_t k = 0; k < swing.size(); ++k)
			for (std::size_t i = 0; i < height.size(); ++i)
				height[i] += scale * swing[k] * figure->modes[k].shape[i];
		for (auto &h : height)
			h = std::tanh(h);
	}
}
