// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/piano/SoundboardSolver.h"
#include <cmath>
#include <stdexcept>
#include "core/engine/CoreConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		using namespace board;

		// Solve one rectangular family of the low plate or the representative
		// inter-rib bay. Wave numbers are fixed by simply supported boundaries.
		void solveRegion(Soundboard &result, bool bay)
		{
			const double length = bay ? RIB_SPACING : LENGTH;
			const double width = bay ? BAY_LENGTH : WIDTH;
			const double area = length * width;
			const double mass = bay ? DENSITY * THICKNESS * area : MASS;
			const double upper = bay ? LIMIT_HZ : TRANSITION_HZ;
			// Infer D / surface density from the measured low-band spacing.
			// In the bay use the directional constitutive relations instead.
			grm::Network material;
			material.add_node("modalMass", mass);
			material.add_node("air", AIR_DENSITY, false, true);
			material.add_node("radiation", 1.0);
			material.add_log("Rayleigh pressure", {{"radiation", 1.0}, {"modalMass", 0.5}, {"air", -1.0}},
							 std::log10(area / (2.0 * PI * REFERENCE_DISTANCE)), GRM_EXACT_SIGMA_DEX);
			material.add_node("dx", 1.0);
			material.add_node("dy", 1.0);
			material.add_node("mixed", 1.0);
			material.add_log("mode normalization", {{"modalMass", 1.0}}, std::log10(mass / 4.0), GRM_EXACT_SIGMA_DEX);
			if (bay)
			{
				const double coeff = THICKNESS * THICKNESS / (12.0 * DENSITY);
				const double reduced = coeff / (1.0 - POISSON * POISSON * ACROSS / ALONG);
				material.add_log("along grain", {{"dx", 1.0}}, std::log10(ALONG * reduced), GRM_EXACT_SIGMA_DEX);
				material.add_log("orthotropy", {{"dy", 1.0}, {"dx", -1.0}}, std::log10(ACROSS / ALONG), GRM_EXACT_SIGMA_DEX);
				material.add_sum("twisting", {{"mixed", 1.0}, {"dy", -POISSON}}, 2.0 * SHEAR * coeff, GRM_EXACT_SIGMA_DEX);
			}
			else
			{
				material.add_node("spacing", MODAL_SPACING, false, true);
				material.add_log("modal density", {{"dx", 0.5}, {"spacing", -1.0}}, std::log10(area / 2.0), GRM_EXACT_SIGMA_DEX);
				for (const char *name : {"dy", "mixed"})
					material.add_log(name, {{name, 1.0}, {"dx", -1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
			}
			const auto plate = material.solve();
			if (!plate.converged || !(plate.cost <= 1.0))
				throw std::domain_error("Unresolved soundboard material relations");
			const double dx = plate["dx"], dy = plate["dy"], mixed = plate["mixed"];
			for (int m = 1; ; ++m)
			{
				const double kx2 = std::pow(m * PI / length, 2);
				if (kx2 * std::sqrt(dx) >= 2.0 * PI * upper)
					break;
				for (int n = 1; ; ++n)
				{
					const double ky2 = std::pow(n * PI / width, 2);
					const double w2 = dx * kx2 * kx2 + 2.0 * mixed * kx2 * ky2 + dy * ky2 * ky2;
					const double hz = std::sqrt(w2) / (2.0 * PI);
					if (hz >= upper)
						break;
					if (bay && hz < TRANSITION_HZ)
						continue;
					grm::Network network;
					network.add_node("frequency", hz);
					network.add_node("loss", hz * PI * LOSS_FACTOR);
					network.add_log("plate dispersion", {{"frequency", 2.0}}, std::log10(w2 / (4.0 * PI * PI)), GRM_EXACT_SIGMA_DEX);
					network.add_log("loss factor", {{"loss", 1.0}, {"frequency", -1.0}}, std::log10(PI * LOSS_FACTOR), GRM_EXACT_SIGMA_DEX);
					const auto solved = network.solve();
					if (!solved.converged || !(solved.cost <= 1.0) || result.count >= CAPACITY)
						throw std::domain_error("Soundboard scale exceeds bounds or GRM tolerance");
					const int index = result.count++;
					result.frequency[index] = solved["frequency"];
					result.loss[index] = solved["loss"];
					// Integral of the two sines in the normal direction.
					if ((m & 1) && (n & 1))
						result.pressure[index] = plate["radiation"] * 4.0 / (m * n * PI * PI);
					result.port[index] = std::sin(m * PI * BRIDGE_X) * std::sin(n * PI * BRIDGE_Y) / std::sqrt(plate["modalMass"]);
				}
			}
		}
	}

	const Soundboard &SoundboardSolver::reference()
	{
		static const auto model = []
		{
			Soundboard result;
			grm::Network lid;
			lid.add_node("transmission", 1.0);
			lid.add_node("transition", board::PLAYER_BAND_HZ);
			lid.add_log("audience shadow", {{"transmission", 1.0}}, -board::CLOSED_LOSS_DB / DB_PER_AMPLITUDE_DECADE, GRM_EXACT_SIGMA_DEX);
			lid.add_log("player aperture band", {{"transition", 1.0}}, std::log10(board::PLAYER_BAND_HZ), GRM_EXACT_SIGMA_DEX);
			const auto solved = lid.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved lid transmission");
			result.closedGain = solved["transmission"];
			result.corner = solved["transition"];
			solveRegion(result, false);
			result.plateCount = result.count;
			solveRegion(result, true);
			return result;
		}();
		return model;
	}
}
