// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/MaterialLibrary.h"
#include <algorithm>
#include "core/strings/WireConstants.hpp"

namespace instrument
{
	namespace
	{
		// Sources (spread = half-range of the published values, used as the GRM measurement sigma):
		// - Steel: carbon steel, rho 7850 kg/m3, E 200 GPa, nu 0.29 (ASM Handbook vol. 1; piano wire E = 2.0e11 Pa
		//   in Chaigne & Askenfelt, JASA 95(2), 1994).
		// - Brass: cartridge brass UNS C26000, rho 8530 kg/m3, E 110 GPa, nu 0.33 (Copper Development Association).
		// - Bell bronze: UNS C91300 (81Cu-19Sn) as cast, rho 8600 kg/m3, E 100 GPa, nu 0.34 (MakeItFrom, UNS C91300
		//   "Alloy A Bell Metal"); tin content changes E (Archives of Metallurgy and Materials, 2021).
		// - Aluminium: 6061-T6, rho 2700 kg/m3, E 68.9 GPa, nu 0.33 (ASM Aerospace Specification Metals).
		// - Glass: soda-lime, rho 2500 kg/m3, E 72 GPa, nu 0.23 (Shelby, Introduction to Glass Science, 2005).
		// - Rosewood: Honduras rosewood (Dalbergia stevensonii), rho 1025 kg/m3 (Rare Woods USA, dry), E along the grain
		//   21.3-23 GPa (IRCAM Modalys material table, rosewood); nu 0.30 (typical hardwood LR).
		// - Spruce: Sitka spruce at 12 % moisture, rho 449 kg/m3, E_L 10.8 GPa (USDA Wood Handbook, FPL-GTR-190,
		//   ch. 4-5); nu_LR 0.37.
		// - Nylon: PA 6,6 unfilled, rho 1140 kg/m3 (ASTM D792), E 2.4-3.8 GPa (Proto Labs, Xometry datasheets); nu 0.39.
		// - Mylar: PET film (Mylar A), rho 1390 kg/m3 (ASTM D1505), E 3.6-3.8 GPa MD (DuPont Teijin Mylar A datasheet,
		//   other grades up to 5.1 GPa); nu 0.38.
		// - Goatskin: dried skin, E 0.4 (85 % humidity) to 1.2 GPa (30 %) (parchment, Heritage Science 8, 2020,
		//   s40494-020-0360-0). Density estimated from a calfskin head of 0.412 kg/m2 (Fletcher & Bassett, JASA 64, 1978)
		//   at a usual 0.35-0.4 mm; nu estimated.
		// - Coconut shell: rho 1490 +/- 220 kg/m3 (helium pycnometer) and E 4.6 GPa by indentation at 30 C (Ganou Koungang et al.,
		//   Mater. Res. Express 7, 105306, 2020); 1.7-1.9 GPa in tension once soaked, nu 0.33 (Gludovatz et al., JMBBM 76, 2017),
		//   8-10 GPa elsewhere (cited by Silliman & Schniepp, Wood Sci. Technol. 59, 2025): a wide spread.
		// - Gut: harp strings, rho 1283 to 1329 kg/m3 (Lynch-Aird & Woodhouse, Materials 16(15), 5444, 2023, table 1), E 5.5 to
		//   6.5 GPa, much the same at any stress (the same, Materials 11(11), 2160, 2018); nu estimated.
		// - Silk: of the silkworm, rho 1300 to 1380 kg/m3, E 5 to 6 GPa (IRCAM Modalys material table); nu estimated.
		// - Snakeskin: python, 0.5 to 0.6 mm thick on an erhu. No density nor modulus of a dried one is published: those of the
		//   goatskin, borrowed, with a wider spread.
		// What a string loses: WireConstants.
		constexpr double METAL = wires::VISCOELASTIC_ANGLE, SOFT = wires::NYLON_ANGLE, INNER = wires::THERMOELASTIC_LOSS;
		const MaterialProperties MATERIALS[MATERIAL_COUNT] = {
			{"Steel", 7850.0, 200.0e9, 0.29, 0.01, 0.03, METAL, INNER},
			{"Brass", 8530.0, 110.0e9, 0.33, 0.01, 0.05, METAL, INNER},
			{"Bell Bronze", 8600.0, 100.0e9, 0.34, 0.02, 0.10, METAL, INNER},
			{"Aluminium", 2700.0, 68.9e9, 0.33, 0.01, 0.02, METAL, INNER},
			{"Glass", 2500.0, 72.0e9, 0.23, 0.02, 0.05, wires::GLASS_ANGLE, INNER},
			{"Rosewood", 1025.0, 22.0e9, 0.30, 0.08, 0.04, wires::WOOD_ANGLE, INNER},
			{"Spruce", 449.0, 10.8e9, 0.37, 0.10, 0.10, wires::WOOD_ANGLE, INNER},
			{"Nylon", 1140.0, 3.0e9, 0.39, 0.02, 0.23, SOFT, INNER},
			{"Mylar", 1390.0, 3.8e9, 0.38, 0.01, 0.15, SOFT, INNER},
			{"Goatskin", 1100.0, 0.8e9, 0.40, 0.20, 0.50, SOFT, INNER},
			{"Coconut Shell", 1490.0, 4.6e9, 0.33, 0.15, 0.60, wires::WOOD_ANGLE, INNER},
			{"Gut", 1310.0, 6.0e9, 0.40, 0.02, 0.09, SOFT, INNER},
			{"Silk", 1340.0, 5.5e9, 0.38, 0.03, 0.09, SOFT, INNER},
			{"Snakeskin", 1100.0, 0.8e9, 0.40, 0.30, 0.60, SOFT, INNER},
		};
	}

	const MaterialProperties &MaterialLibrary::get(int materialId)
	{
		return MATERIALS[std::clamp(materialId, 0, MATERIAL_COUNT - 1)];
	}

	std::vector<std::string> MaterialLibrary::names()
	{
		std::vector<std::string> list;
		for (const auto &m : MATERIALS)
			list.emplace_back(m.name);
		return list;
	}
}
