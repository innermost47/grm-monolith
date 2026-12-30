// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/bridge/TableWoods.h"
#include <algorithm>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "models/bodies/MaterialId.hpp"

namespace instrument
{
	namespace
	{
		// Density and bending modulus at 12 % moisture from The Wood Database: tun (Toona ciliata, sold as Australian red
		// cedar) 485 kg/m3 and 9.22 GPa, teak 655 and 12.28, western red cedar 370 and 7.66, paulownia 280 and 4.38. Sitka
		// spruce: 449 and 9.9 (Wood Handbook FPL-GTR-282, tables 4-3b and 5-3b). A bending test includes shear: the modulus
		// along the grain is 10 % higher (Wood Handbook, note of table 5-1).
		constexpr double BENDING_TO_YOUNG = 1.10;

		// Shares of that modulus across the grain and in shear, same table 5-1. The three woods it does not list borrow the
		// nearest one it does: African mahogany for tun (same family) and teak, yellow poplar for paulownia (light hardwood).
		// A tabli is carved out of a thick plank whose cut is not documented: halfway between both cuts. A guitar top and a
		// guzheng table are cut on the quarter.
		constexpr double MAHOGANY_ACROSS = 0.5 * (0.111 + 0.050), MAHOGANY_SHEAR = 0.5 * (0.088 + 0.059), MAHOGANY_POISSON = 0.297;

		constexpr TableWood wood(const char *name, double density, double bending, double across, double shear, double poisson)
		{
			const double along = BENDING_TO_YOUNG * bending;
			return {name, density, along, across * along, shear * along, poisson, body::WOOD_LOSS};
		}

		constexpr TableWood WOODS[] = {
			wood("Tun", 485.0, 9.22e9, MAHOGANY_ACROSS, MAHOGANY_SHEAR, MAHOGANY_POISSON),
			wood("Teak", 655.0, 12.28e9, MAHOGANY_ACROSS, MAHOGANY_SHEAR, MAHOGANY_POISSON),
			wood("Spruce", 449.0, 9.9e9, 0.078, 0.064, 0.372),
			wood("Red Cedar", 370.0, 7.66e9, 0.081, 0.087, 0.378),
			wood("Paulownia", 280.0, 4.38e9, 0.092, 0.075, 0.318),
		};
	}

	const TableWood &TableWoods::get(int id)
	{
		static const auto stretched = [](int material, double thickness)
		{
			const auto &hide = MaterialLibrary::get(material);
			return TableWood{hide.name, hide.density, hide.young, hide.young, hide.young / (2.0 * (1.0 + hide.poisson)), hide.poisson, body::SKIN_LOSS, thickness};
		};
		static const TableWood goat = stretched(MATERIAL_GOATSKIN, body::GOATSKIN_THICKNESS), python = stretched(MATERIAL_SNAKESKIN, body::SNAKESKIN_THICKNESS);
		return id == Goatskin ? goat : id == Snakeskin ? python : WOODS[std::clamp(id, 0, static_cast<int>(Goatskin) - 1)];
	}

	std::vector<std::string> TableWoods::names()
	{
		std::vector<std::string> list;
		for (int id = 0; id < Count; ++id)
			list.emplace_back(get(id).name);
		return list;
	}
}
