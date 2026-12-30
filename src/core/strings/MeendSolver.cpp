// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/MeendSolver.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include "core/bodies/MaterialLibrary.h"
#include "core/strings/Meend.h"
#include "core/strings/MeendConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		// The wire of the main string of a sitar, on which the pull of a finger was observed.
		OpenString observed() { return StringSetSolver::wire(Sitar, courses::SITAR_COUNT - 1); }

		double tensionOf(const OpenString &wire)
		{
			const double wave = 2.0 * wire.length * wire.hz;
			return wire.tension > 0.0 ? wire.tension : MaterialLibrary::get(wire.material).density * PI * wire.diameter * wire.diameter / 4.0 * wave * wave;
		}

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

	MeendLaw MeendSolver::fretted(const OpenString &ref, double hz, double &tension)
	{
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
		static const double force = requiredForce(meend::PARDA_REACH);
		return force;
	}

	double MeendSolver::requiredForce(double availableTravel)
	{
		const auto main = observed();
		double easiest = std::numeric_limits<double>::infinity();
		for (int parda = 1; parda <= meend::PARDA_COUNT; ++parda)
		{
			double tension = 0.0;
			const auto law = fretted(main, main.hz * std::exp2(parda / SEMITONES_PER_OCTAVE), tension);
			if (Meend::pitchRatio(law, availableTravel) < meend::OBSERVED_RATIO)
				continue;
			const double pull = solvePull([law](double d) { return std::log10(Meend::pitchRatio(law, d) / meend::OBSERVED_RATIO); });
			easiest = std::min(easiest, tension * Meend::fingerForce(law, pull));
		}
		if (!std::isfinite(easiest))
			throw std::domain_error("No parda reaches the observed meend");
		return easiest;
	}

	MeendTiming MeendSolver::timing(double manualMs)
	{
		grm::Network network;
		// Minimum jerk on [0,1]. Starting at rest eliminates the constant,
		// linear and quadratic terms. Solve the three endpoint constraints.
		const int a = network.add_node("cubic", 1.0);
		const int b = network.add_node("quartic", 1.0);
		const int c = network.add_node("quintic", 1.0);
		network.add_fn("arrival", {"cubic", "quartic", "quintic"}, [=](const grm::Values &v)
			{ return std::log10((v[a] + v[c]) / (1.0 + v[b])); }, GRM_EXACT_SIGMA_DEX);
		network.add_fn("zero speed", {"cubic", "quartic", "quintic"}, [=](const grm::Values &v)
			{ return std::log10((3.0 * v[a] + 5.0 * v[c]) / (4.0 * v[b])); }, GRM_EXACT_SIGMA_DEX);
		network.add_fn("zero acceleration", {"cubic", "quartic", "quintic"}, [=](const grm::Values &v)
			{ return std::log10((6.0 * v[a] + 20.0 * v[c]) / (12.0 * v[b])); }, GRM_EXACT_SIGMA_DEX);
		if (manualMs > 0.0)
		{
			network.add_node("duration", meend::DEFAULT_MS / 1000.0);
			network.add_log("keyboard time", {{"duration", 1.0}}, std::log10(manualMs / 1000.0), GRM_EXACT_SIGMA_DEX);
		}
		else
		{
			// The recorded fret is unknown. Use one reproducible reference on our main wire.
			static const double distance = []
			{
				double tension = 0.0;
				const auto law = fretted(observed(), Tuning::noteFrequency(meend::REFERENCE_KEY), tension);
				const double ratio = std::exp2(meend::WHOLE_TONE / SEMITONES_PER_OCTAVE);
				return solvePull([=](double d) { return std::log10(Meend::pitchRatio(law, d) / ratio); });
			}();
			network.add_node("travel", meend::PARDA_REACH);
			network.add_log("reference travel", {{"travel", 1.0}}, std::log10(distance), GRM_EXACT_SIGMA_DEX);
			const auto calibrate = [&](const std::string &name, double duration, double arrival)
			{
				network.add_node(name, 1.0);
				network.add_log(name + " time scale", {{name, 1.0}, {"travel", 1.0}},
					std::log10(duration * duration / arrival), GRM_EXACT_SIGMA_DEX);
			};
			calibrate("up", meend::UP_SECONDS, meend::UP_ARRIVAL);
			calibrate("down", meend::DOWN_SECONDS, meend::DOWN_ARRIVAL);
		}
		const auto solved = network.solve();
		if (!solved.converged || !(solved.cost <= 1.0))
			throw std::domain_error("Unresolved keyboard meend");
		auto timing = manualMs > 0.0 ? MeendTiming{0.0, 0.0, solved["duration"]}
			: MeendTiming{solved["up"], solved["down"], 0.0};
		timing.cubic = solved["cubic"];
		timing.quartic = solved["quartic"];
		timing.quintic = solved["quintic"];
		return timing;
	}

	MeendLaw MeendSolver::pressed(const OpenString &wire, double tension)
	{
		// Only the core of a wound string stretches.
		const auto &pulled = MaterialLibrary::get(wire.core > 0.0 ? MATERIAL_STEEL : wire.material);
		const double thick = wire.core > 0.0 ? wire.core : wire.diameter;
		MeendLaw law;
		law.kind = MeendKind::Press;
		law.speaking = wire.length;
		law.behind = courses::guzhengRail(wire.length) - wire.length;
		law.stiffness = pulled.young * PI * thick * thick / (4.0 * tension);
		const double ceiling = std::exp2(meend::PRESS_SEMITONES / SEMITONES_PER_OCTAVE);
		law.reach = solvePull([law, ceiling](double d) { return std::log10(Meend::pitchRatio(law, d) / ceiling); });
		return law;
	}

	void MeendSolver::apply(const BodyModuleParams &params, NoteMap &map)
	{
		map.timing = {};
		std::fill(std::begin(map.meend), std::end(map.meend), MeendLaw{});
		if (map.active && courses::pressedLayout(map.stringSet))
		{
			for (int k = 0; k < NOTE_MAP_SIZE; ++k)
			{
				const double hz = Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + k);
				const auto wire = StringSetSolver::wire(map.stringSet, StringSetSolver::select(map.stringSet, hz, params.stringCourse), params.matter);
				map.meend[k] = pressed(wire, tensionOf(wire) * hz * hz / (wire.hz * wire.hz));
			}
			return;
		}
		if (!map.active || !courses::pulledLayout(map.stringSet))
			return;
		const double force = fingerForce();
		const double ceiling = std::exp2(meend::MAX_SEMITONES / SEMITONES_PER_OCTAVE);
		for (int k = 0; k < NOTE_MAP_SIZE; ++k)
		{
			const double hz = Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + k);
			const auto wire = StringSetSolver::wire(map.stringSet, StringSetSolver::select(map.stringSet, hz, params.stringCourse), params.matter);
			if (!(hz > wire.hz))
				continue; // an open string has no parda to pull it along
			double tension = 0.0;
			auto law = fretted(wire, hz, tension);
			const double share = force / tension;
			law.reach = Meend::fingerForce(law, meend::PARDA_REACH) <= share ? meend::PARDA_REACH
				: solvePull([law, share](double d) { return std::log10(Meend::fingerForce(law, d) / share); });
			if (Meend::pitchRatio(law, law.reach) > ceiling)
				law.reach = solvePull([law, ceiling](double d) { return std::log10(Meend::pitchRatio(law, d) / ceiling); });
			map.meend[k] = law;
		}
	}
}
