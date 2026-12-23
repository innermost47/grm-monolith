// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TableRipple.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace instrument::light
{
	namespace
	{
		constexpr int SIDE = TableFigure::SIDE, PARTIALS = 6; // the loudest ones
		constexpr float CREST = 2.5f;						  // from the mean height of a swinging table to its highest points
		constexpr double PACE = 0.04;						  // turns per second for the square root of 1 Hz
		constexpr int FINE = 3;								  // points drawn from one of the figure to the next
		constexpr float SHADE = 1.5f, DEEPEST = 0.42f;		  // how the slope turns into light, and how far it goes
	}

	void TableRipple::follow(const TableFigure *figure, const LightBoard::Module &light, double time)
	{
		height.clear();
		if (figure == nullptr || figure->modes.empty() || light.loudness <= 0.0f)
			return;
		std::array<int, PITCHES> order;
		for (int p = 0; p < PITCHES; ++p)
			order[static_cast<std::size_t>(p)] = p;
		const auto level = [&light](int p) { return light.level[static_cast<std::size_t>(p)]; };
		std::partial_sort(order.begin(), order.begin() + PARTIALS, order.end(), [&level](int a, int b) { return level(a) > level(b); });

		// What each mode is at now, all partials together. A partial between two modes moves both.
		std::vector<float> now(figure->modes.size(), 0.0f);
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
			for (std::size_t k = 0; k < now.size(); ++k)
				now[k] += static_cast<float>(loud * (parts[k] * turn).real());
		}

		height.assign(SIDE * SIDE, 0.0f);
		float power = 0.0f; // of the shapes themselves, the same for every mode of a table
		for (const float v : figure->modes.front().shape)
			power += v * v;
		const float scale = 1.0f / (CREST * std::sqrt(power / (SIDE * SIDE)) + 1e-9f);
		for (std::size_t k = 0; k < now.size(); ++k)
			for (std::size_t i = 0; i < height.size(); ++i)
				height[i] += scale * now[k] * figure->modes[k].shape[i];
		for (auto &h : height)
			h = std::tanh(h);
	}

	juce::Image TableRipple::relief() const
	{
		if (height.empty())
			return {};
		const auto at = [this](int row, int column)
		{ return height[static_cast<std::size_t>(std::clamp(row, 0, SIDE - 1) * SIDE + std::clamp(column, 0, SIDE - 1))]; };
		// Rising to the right and to the tail, it faces the lamp.
		std::array<float, SIDE * SIDE> faces;
		for (int row = 0; row < SIDE; ++row)
			for (int column = 0; column < SIDE; ++column)
				faces[static_cast<std::size_t>(row * SIDE + column)] = at(row, column + 1) - at(row, column - 1) + at(row - 1, column) - at(row + 1, column);

		constexpr int WIDE = FINE * (SIDE - 1) + 1;
		juce::Image image(juce::Image::ARGB, WIDE, WIDE, true);
		juce::Image::BitmapData pixels(image, juce::Image::BitmapData::writeOnly);
		for (int y = 0; y < WIDE; ++y)
			for (int x = 0; x < WIDE; ++x)
			{
				const int row = std::min(y / FINE, SIDE - 2), column = std::min(x / FINE, SIDE - 2);
				const float up = static_cast<float>(y - FINE * row) / FINE, across = static_cast<float>(x - FINE * column) / FINE;
				const auto *corner = &faces[static_cast<std::size_t>(row * SIDE + column)];
				const float light = (1.0f - up) * (corner[0] + across * (corner[1] - corner[0])) + up * (corner[SIDE] + across * (corner[SIDE + 1] - corner[SIDE]));
				const auto tint = light > 0.0f ? juce::Colours::white : juce::Colours::black;
				pixels.setPixelColour(x, WIDE - 1 - y, tint.withAlpha(DEEPEST * std::tanh(SHADE / DEEPEST * std::abs(light))));
			}
		return image;
	}

	std::vector<float> TableRipple::section(float along) const
	{
		if (height.empty())
			return {};
		const auto row = static_cast<std::ptrdiff_t>(std::lround(std::clamp(along, 0.0f, 1.0f) * (SIDE - 1)));
		return {height.begin() + row * SIDE, height.begin() + (row + 1) * SIDE};
	}
}
