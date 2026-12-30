// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/bodies/SymmetricModes.h"
#include "models/strings/TablePlate.hpp"

namespace instrument
{
	// How the table of a string instrument moves, over the air its bowl holds: a shallow shell of wood, stiffer along the
	// grain, or a stretched skin, on a wall that bends a little as the rim turns. Nothing is drawn beforehand. The motion is
	// any mix of (1 - r^2) P_i(x) P_j(y) up to a total degree, r = 1 on the rim, and the modes are the mixes whose bending,
	// stretching and air balance their inertia (Rayleigh and Ritz). An arched table must stretch to bend: its forces follow
	// from an Airy function, a mix of (1 - r^2)^2 P_i(x) P_j(y), whose rim is free to slide in its own plane: a gourd is too
	// thin to hold it there.
	class TableModes
	{
	public:
		explicit TableModes(const TablePlate &plate);

		int count() const { return static_cast<int>(found.size()); }
		double squared(int mode) const; // (rad/s)^2
		// For a modal mass of 1 kg, from the middle of the table (m): x across the strings, y towards the neck.
		double at(int mode, double x, double y) const;
		// The same for the lowest `modes` at once, on a square of `side` points around the table: from the tail to the neck, then
		// left to right, one mode after the other. 0 out of the table.
		std::vector<float> draw(int modes, int side) const;
		// Air pushed out per unit of motion, sound hole included (m^2 / kg^(1/2)).
		double flow(int mode) const;
		// The same, each point of the table being `kx` x + `ky` y radians nearer to the listener.
		double towards(int mode, double kx, double ky) const;

		static constexpr int DEGREE = 12; // 91 motions, 92 with the air of a sound hole

	private:
		// Motions that are even or odd across, and along: they never mix.
		struct Family
		{
			bool oddAcross, oddAlong;
			std::vector<int> across, along; // degrees of each motion
			SymmetricModes modes;
			std::vector<double> drawn; // each mode at each node of the grid
		};
		struct Place
		{
			int family, mode;
		};
		Family solve(const TablePlate &plate, bool oddAcross, bool oddAlong) const;
		const Family &of(int mode) const { return families[static_cast<std::size_t>(found[static_cast<std::size_t>(mode)].family)]; }

		double halfAcross, halfAlong, plug;
		std::vector<Family> families;
		std::vector<Place> found; // from the lowest
	};
}
