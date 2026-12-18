// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/StringBridgeSolver.h"
#include <cmath>
#include <stdexcept>
#include <string>
#include "core/StringSetConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	void StringBridgeSolver::apply(const BodyModuleParams &params, NoteMap &map)
	{
		if (!map.active || params.geom != GEOM_STRING || map.pianoKeys)
			return;
		const auto selection = params.stringBridge;
		const bool follow = selection == FollowStringSet;
		if (selection == GuitarBridge || selection == GuitarWithJawari || (follow && map.stringSet == ClassicalGuitar))
			map.soundboard = &guitar();
		if (selection == JawariBridge || selection == GuitarWithJawari || (follow && map.stringSet == Sitar))
			map.jawari = &jawari();
	}

	const Soundboard &StringBridgeSolver::guitar()
	{
		using namespace bridge;
		static const Soundboard model = []
		{
			// Partial fractions of the plate velocity in Christensen & Vistisen
			// Eq. 6a. The two positive residues sum to one and put the zero
			// between the two poles at the Helmholtz frequency.
			const double lo = LOWER_HZ * LOWER_HZ, hi = UPPER_HZ * UPPER_HZ;
			const double hole = HOLE_HZ * HOLE_HZ;
			grm::Network network;
			network.add_node("lower", 0.5);
			network.add_node("upper", 0.5);
			network.add_sum("inertia", {{"lower", 1.0}, {"upper", 1.0}}, 1.0, GRM_EXACT_SIGMA_DEX);
			network.add_sum("antiresonance", {{"lower", hi / hole}, {"upper", lo / hole}}, 1.0, GRM_EXACT_SIGMA_DEX);
			const double radiation = AIR_DENSITY * PISTON_AREA / (4.0 * PI * board::REFERENCE_DISTANCE);
			const auto mode = [&](const std::string &name, double f, double q)
			{
				network.add_node(name + "Port", 1.0);
				network.add_node(name + "Loss", 1.0);
				network.add_node(name + "Pressure", radiation);
				network.add_log(name + " mobility", {{name + "Port", 2.0}, {name, -1.0}},
					-std::log10(PLATE_MASS), GRM_EXACT_SIGMA_DEX);
				network.add_log(name + " half width", {{name + "Loss", 1.0}},
					std::log10(PI * f / q), GRM_EXACT_SIGMA_DEX);
				// Eq. 11 includes air moving through the hole. The lower mode
				// changes polarity, a sign applied after solving magnitudes.
				network.add_log(name + " monopole", {{name + "Pressure", 1.0}, {name + "Port", -1.0}},
					std::log10(radiation * f * f / std::abs(f * f - hole)), GRM_EXACT_SIGMA_DEX);
			};
			mode("lower", LOWER_HZ, LOWER_Q);
			mode("upper", UPPER_HZ, UPPER_Q);
			const auto result = network.solve();
			if (!result.converged || !(result.cost <= 1.0))
				throw std::domain_error("Unresolved guitar plate and air modes");
			Soundboard out;
			out.count = out.plateCount = 2;
			out.frequency[0] = LOWER_HZ;
			out.frequency[1] = UPPER_HZ;
			out.port[0] = result["lowerPort"];
			out.port[1] = result["upperPort"];
			out.loss[0] = result["lowerLoss"];
			out.loss[1] = result["upperLoss"];
			out.pressure[0] = -result["lowerPressure"];
			out.pressure[1] = result["upperPressure"];
			return out;
		}();
		return model;
	}

	const JawariProfile &StringBridgeSolver::jawari()
	{
		using namespace bridge;
		static const JawariProfile profile = []
		{
			grm::Network network;
			// Dimensionless tangent condition, gamma = 1 - sqrt(1 - B/L).
			// Offset from this tangent leaves a gap proportional to distance squared.
			const double length = courses::SITAR_LENGTH + PARABOLA_BASE / 2.0;
			network.add_node("free", 1.0);
			network.add_node("lip", RIGHT_END - PARABOLA_BASE / 2.0);
			network.add_node("curvature", 1.0);
			network.add_log("tangency", {{"free", 2.0}}, std::log10(1.0 - PARABOLA_BASE / length), GRM_EXACT_SIGMA_DEX);
			network.add_sum("exposed lip", {{"lip", 1.0 / length}, {"free", -1.0}}, RIGHT_END / length - 1.0, GRM_EXACT_SIGMA_DEX);
			network.add_log("apex", {{"curvature", 1.0}}, std::log10(4.0 * HEIGHT / (PARABOLA_BASE * PARABOLA_BASE)), GRM_EXACT_SIGMA_DEX);
			for (int i = 0; i < CONTACTS; ++i)
			{
				const auto id = std::to_string(i);
				const double fraction = (i + 1.0) / CONTACTS;
				network.add_node("gap" + id, HEIGHT);
				network.add_log("parabola" + id, {{"gap" + id, 1.0}, {"curvature", -1.0}, {"lip", -2.0}},
					2.0 * std::log10(fraction), GRM_EXACT_SIGMA_DEX);
			}
			const auto result = network.solve();
			if (!result.converged || !(result.cost <= 1.0) || !(result["lip"] > 0.0))
				throw std::domain_error("Unresolved jawari profile");
			JawariProfile out;
			out.tangent = RIGHT_END - result["lip"];
			for (int i = 0; i < CONTACTS; ++i)
			{
				out.distance[i] = result["lip"] * (i + 1.0) / CONTACTS;
				out.gap[i] = result["gap" + std::to_string(i)];
			}
			return out;
		}();
		return profile;
	}
}
