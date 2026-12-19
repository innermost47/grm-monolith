// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/MeendSolver.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include "core/MaterialLibrary.h"
#include "core/Meend.h"
#include "core/MeendConstants.hpp"
#include "core/StringSetConstants.hpp"
#include "core/StringSetSolver.h"
#include "core/Tuning.h"
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		// The pull at which `relation` (a function of the pull) vanishes, between rest and the parda's end.
		template <class Relation>
		double solvePull(Relation relation)
		{
			grm::Network network;
			const int pull = network.add_node("pull", meend::PARDA_REACH / 2.0);
			network.add_fn("pull law", {"pull"}, [=](const grm::Values &v) { return relation(v[pull]); }, GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved meend");
			return solved["pull"];
		}
	}

	MeendLaw MeendSolver::fretted(int wire, double hz, double &tension)
	{
		const auto ref = StringSetSolver::wire(Sitar, wire);
		const auto &material = MaterialLibrary::get(ref.material);
		const double area = PI * ref.diameter * ref.diameter / 4.0;
		grm::Network network;
		network.add_node("mu", material.density * area);
		network.add_node("T", 50.0);
		network.add_node("speaking", ref.length);
		network.add_node("stiffness", 100.0);
		network.add_log("wire mass", {{"mu", 1.0}}, std::log10(material.density * area), GRM_EXACT_SIGMA_DEX);
		network.add_log("open tuning", {{"T", 1.0}, {"mu", -1.0}}, 2.0 * std::log10(2.0 * ref.length * ref.hz), GRM_EXACT_SIGMA_DEX);
		// A parda shortens the speaking length; the tension is the open string's.
		network.add_log("stop", {{"speaking", 1.0}}, std::log10(ref.length * ref.hz / hz), GRM_EXACT_SIGMA_DEX);
		network.add_log("axial stiffness", {{"stiffness", 1.0}, {"T", 1.0}}, std::log10(material.young * area), GRM_EXACT_SIGMA_DEX);
		const auto solved = network.solve();
		if (!solved.converged || !(solved.cost <= 1.0))
			throw std::domain_error("Unresolved fretted wire");
		tension = solved["T"];
		return {solved["speaking"], ref.length - solved["speaking"], solved["stiffness"], 0.0};
	}

	double MeendSolver::fingerForce()
	{
		static const double force = []
		{
			const int main = courses::SITAR_COUNT - 1;
			const double open = StringSetSolver::wire(Sitar, main).hz;
			double easiest = std::numeric_limits<double>::infinity();
			for (int parda = 1; parda <= meend::PARDA_COUNT; ++parda)
			{
				double tension = 0.0;
				const auto law = fretted(main, open * std::exp2(parda / SEMITONES_PER_OCTAVE), tension);
				if (Meend::pitchRatio(law, meend::PARDA_REACH) < meend::OBSERVED_RATIO)
					continue;
				const double pull = solvePull([law](double d) { return std::log10(Meend::pitchRatio(law, d) / meend::OBSERVED_RATIO); });
				easiest = std::min(easiest, tension * Meend::fingerForce(law, pull));
			}
			if (!std::isfinite(easiest))
				throw std::domain_error("No parda reaches the observed meend");
			return easiest;
		}();
		return force;
	}

	void MeendSolver::apply(const BodyModuleParams &params, NoteMap &map)
	{
		std::fill(std::begin(map.meend), std::end(map.meend), MeendLaw{});
		if (!map.active || map.stringSet != Sitar)
			return;
		const double force = fingerForce();
		for (int k = 0; k < NOTE_MAP_SIZE; ++k)
		{
			const double hz = Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + k);
			const int wire = StringSetSolver::select(Sitar, hz, params.stringCourse);
			if (wire < 0 || !(hz > StringSetSolver::wire(Sitar, wire).hz))
				continue; // an open string has no parda to pull it along
			double tension = 0.0;
			auto law = fretted(wire, hz, tension);
			const double share = force / tension;
			law.reach = Meend::fingerForce(law, meend::PARDA_REACH) <= share ? meend::PARDA_REACH
				: solvePull([law, share](double d) { return std::log10(Meend::fingerForce(law, d) / share); });
			map.meend[k] = law;
		}
	}
}
