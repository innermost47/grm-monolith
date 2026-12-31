// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/NoteMapSolver.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include "grm.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/Reeds.h"
#include "core/tuning/Tuning.h"

namespace instrument
{
	namespace
	{
		constexpr int DIMENSIONS = 3;
		const char *const DIMENSION_NAMES[DIMENSIONS] = {"size", "thickness", "tension"};

		BodyModuleParams withDimensions(const BodyModuleParams &base, const grm::Values &v, const int (&nodes)[DIMENSIONS])
		{
			BodyModuleParams q = base;
			q.size = v[nodes[0]];
			q.thickness = v[nodes[1]];
			q.tension = v[nodes[2]];
			return q;
		}
	}

	void NoteMapSolver::solve(const Topology &topology, const BodyModuleParams &params, NoteMap &outMap)
	{
		const double ownF0 = topology.fundamental(params);
		if (!(ownF0 > 0.0) || !std::isfinite(ownF0))
			throw std::domain_error("body without a fundamental");

		const ScalingLaw law = Flutes::is(params) ? Flutes::scaling(params, topology.scaling()) : Reeds::is(params) ? Reeds::scaling(params, topology.scaling()) : topology.scaling();
		const DimensionScaling scaling[DIMENSIONS] = {law.size, law.thickness, law.tension};
		const double knobs[DIMENSIONS] = {params.size, params.thickness, params.tension};
		double guess[DIMENSIONS] = {knobs[0], knobs[1], knobs[2]};

		for (int k = 0; k < NOTE_MAP_SIZE; ++k)
		{
			const double frequency = Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + k);
			const double decades = std::log10(frequency / ownF0);

			grm::Network net;
			int nodes[DIMENSIONS];
			std::map<std::string, grm::Measurement> measured;
			for (int d = 0; d < DIMENSIONS; ++d)
			{
				nodes[d] = net.add_node(DIMENSION_NAMES[d], guess[d]);
				const DimensionScaling &s = scaling[d];
				const double limit = s.ceiling > 0.0 ? s.ceiling / frequency : std::numeric_limits<double>::infinity();
				if (s.role == ScalingRole::Pinned)
					measured[DIMENSION_NAMES[d]] = {std::min(knobs[d], limit), GRM_EXACT_SIGMA_DEX};
				else if (s.role == ScalingRole::Scaled)
					measured[DIMENSION_NAMES[d]] = {std::min(knobs[d] * std::pow(10.0, s.exponent * decades), limit),
													s.spread * std::abs(decades) + GRM_EXACT_SIGMA_DEX};
			}

			// The body's law: it plays the note.
			net.add_fn("law", {DIMENSION_NAMES[0], DIMENSION_NAMES[1], DIMENSION_NAMES[2]},
					   [&topology, &params, &nodes, frequency](const grm::Values &v)
					   {
						   const double f = topology.fundamental(withDimensions(params, v, nodes));
						   return std::log10(std::max(f, 1e-30)) - std::log10(frequency);
					   },
					   GRM_EXACT_SIGMA_DEX);

			const grm::Result result = net.solve(measured);
			BodyScale &scale = outMap.notes[k];
			double *const logs[DIMENSIONS] = {&scale.logSize, &scale.logThickness, &scale.logTension};
			for (int d = 0; d < DIMENSIONS; ++d)
			{
				const double solved = result.values[static_cast<size_t>(nodes[d])];
				if (!(solved > 0.0) || !std::isfinite(solved))
					throw std::domain_error("note map: non-physical body");
				*logs[d] = std::log(solved / knobs[d]);
				guess[d] = solved; // the next semitone starts from this body
			}
		}
		outMap.referenceF0 = ownF0;
		outMap.active = true;
	}

	void NoteMapSolver::regauge(const Topology &topology, const BodyModuleParams &params, double density, NoteMap &outMap)
	{
		auto gauged = params;
		const double by = std::sqrt(density / params.density);
		gauged.thickness *= by;
		solve(topology, gauged, outMap);
		for (auto &note : outMap.notes)
			note.logThickness += std::log(by);
		outMap.referenceF0 = topology.fundamental(params);
	}
}
