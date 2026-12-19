// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/TarabSolver.h"
#include <array>
#include <cmath>
#include <stdexcept>
#include "core/MaterialLibrary.h"
#include "core/StringBridgeSolver.h"
#include "core/StringSetConstants.hpp"
#include "core/TarabTuning.h"
#include "core/Tuning.h"
#include "core/topologies/StringTopology.h"
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		TarabWire solveWire(int note)
		{
			const auto &steel = MaterialLibrary::get(MATERIAL_STEEL);
			const double diameter = tarab::GAUGE_MM * courses::MM;
			const double area = PI * diameter * diameter / 4.0;
			const double f = Tuning::noteFrequency(note);
			const double reference = Tuning::noteFrequency(courses::SITAR_KEYS[courses::SITAR_COUNT - 1]);
			const double length = courses::SITAR_LENGTH;
			grm::Network network;
			network.add_node("mu", area * steel.density);
			network.add_node("T", DEFAULT_BODY_TENSION);
			network.add_node("L", length);
			network.add_node("B", 1.0);
			network.add_node("port", 1.0);
			network.add_node("mass", area * steel.density * length);
			network.add_log("moving mass", {{"mass", 1.0}, {"mu", -1.0}, {"L", -1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
			network.add_log("steel gauge", {{"mu", 1.0}}, std::log10(area * steel.density), GRM_EXACT_SIGMA_DEX);
			// A design constraint, not a measurement of peg positions.
			// Use the stress of the open steel melody string when possible.
			if (f > reference)
				network.add_log("equal stress", {{"T", 1.0}, {"mu", -1.0}},
					2.0 * std::log10(2.0 * length * reference), GRM_EXACT_SIGMA_DEX);
			else
				network.add_log("full scale", {{"L", 1.0}}, std::log10(length), GRM_EXACT_SIGMA_DEX);
			network.add_log("tuning", {{"T", 1.0}, {"mu", -1.0}, {"L", -2.0}},
				2.0 * std::log10(2.0 * f), GRM_EXACT_SIGMA_DEX);
			network.add_log("stiffness", {{"B", 1.0}, {"T", 1.0}, {"L", 2.0}},
				std::log10(StringTopology::bendingForce(steel.young, diameter, 1.0)), GRM_EXACT_SIGMA_DEX);
			network.add_log("end reaction", {{"port", 2.0}, {"L", 1.0}, {"T", -1.0}},
				std::log10(2.0), GRM_EXACT_SIGMA_DEX);
			const auto result = network.solve();
			if (!result.converged || !(result.cost <= 1.0))
				throw std::domain_error("Unresolved sympathetic wire");
			return {f, result["L"], result["T"], result["B"], result["port"], result["mass"]};
		}
	}

	const TarabWire &TarabSolver::wire(int midiNote)
	{
		static const auto table = []
		{
			std::array<TarabWire, MIDI_KEY_COUNT> wires{};
			for (int i = 0; i < MIDI_KEY_COUNT; ++i)
				wires[i] = solveWire(i);
			return wires;
		}();
		return table.at(static_cast<size_t>(midiNote));
	}

	void TarabSolver::apply(const Settings &settings, const std::string &prefix, const BodyModuleParams &params, NoteMap &map)
	{
		if (params.geom != GEOM_STRING || !map.active || settings[prefix + tarab::ENABLE_ID] < 0.5f)
			return;
		const int raga = static_cast<int>(std::lround(settings[prefix + tarab::RAGA_ID]));
		const int tonic = static_cast<int>(std::lround(settings[prefix + tarab::TONIC_ID]));
		auto &plan = map.tarab;
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			const int choice = static_cast<int>(std::lround(settings[prefix + TarabTuning::wireId(i)]));
			const int note = TarabTuning::pitch(raga, tonic, i, choice);
			if (note >= 0)
			{
				plan.wires[i] = &wire(note);
				++plan.count;
			}
		}
		plan.loss = params.loss;
		plan.tilt = params.tilt;
		plan.pickup = params.pickup;
		const double db = settings[prefix + tarab::LEVEL_ID];
		plan.level = db <= -tarab::PICKUP_LIMIT_DB ? 0.0 : std::pow(10.0, db / DB_PER_AMPLITUDE_DECADE);
		plan.solo = plan.count > 0 && settings[prefix + tarab::SOLO_ID] >= 0.5f;
		// A fixed termination has zero mobility. The optional sympathetic
		// support uses the documented two-mode plate as an explicit proxy.
		if (plan.count > 0 && !map.soundboard)
			map.soundboard = &StringBridgeSolver::guitar();
	}
}
