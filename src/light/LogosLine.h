// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <vector>
#include "models/light/LogosPoint.hpp"

namespace instrument::light
{
	// The one line of the Feel view: the edge of the flower. Once round is a bar, its first beat at the top. Each petal pushes it out as far
	// as it sounds. Whoever strikes writes on it, where the bar stands: broad as the stroke is firm, in their colour. The bar that follows
	// writes over it.
	class LogosLine
	{
	public:
		static constexpr int PETALS = 8, SLICES = 1440;
		using Colour = std::array<float, 3>;
		using Points = std::array<LogosPoint, SLICES>;

		LogosLine();
		void dress(int petal, const Colour &colour) { colours[static_cast<std::size_t>(petal)] = colour; }
		void strike(int petal, float strength); // here, now
		void swell(int petal, float strength);	// the last one of that petal turns out to be that firm

		// place: of the bar, 0 to 1; none at rest, where the line is written at its top. heights: how far each petal sounds, 0 to 1.
		// False when nothing moved.
		bool advance(std::optional<double> place, double barSeconds, const std::array<float, PETALS> &heights, double elapsedSeconds);
		const Points &points() const { return line; }
		std::optional<double> pen() const { return now; }
		std::size_t written() const { return strokes.size(); }

		static float angleOf(int petal); // turns, from the top, clockwise

	private:
		struct Stroke
		{
			double at, age; // turns; s
			float strength;
			int petal;
		};
		void bend(const std::array<float, PETALS> &heights);
		void ink(double barSeconds);

		std::array<Colour, PETALS> colours{};
		std::array<float, PETALS> bent{};
		std::vector<Stroke> strokes;
		Points line;
		std::array<std::array<float, PETALS>, SLICES> nearness; // which petals push a place
		std::array<float, SLICES> scallop;
		std::optional<double> now;
		bool fresh = true;
	};
}
