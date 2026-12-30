// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/TarabSolver.h"
#include <array>
#include <algorithm>
#include "core/strings/PluckSolver.h"
#include "core/strings/PluckConstants.hpp"
#include <cmath>
#include <mutex>
#include <stdexcept>
#include "grm.hpp"
#include "core/strings/FreeWireSolver.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/StringBridgeSolver.h"
#include "core/strings/sympathetic/TarabTuning.h"

namespace instrument
{
	namespace
	{
		// One stroke has one squared input budget, independent of the number of wires.
		double strokeShare(int wires)
		{
			if (wires <= 1)
				return 1.0;
			grm::Network network;
			network.add_node("share", 1.0);
			network.add_log("stroke budget", {{"share", 2.0}}, -std::log10(wires), GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved Tarab stroke budget");
			return solved["share"];
		}
	}

	const SteelWire &TarabSolver::wire(StringSet set, int midiNote)
	{
		struct Harness
		{
			std::once_flag strung;
			std::array<SteelWire, MIDI_KEY_COUNT> wires{};
		};
		static std::array<Harness, StringSetCount> harnesses;
		auto &harness = harnesses.at(static_cast<size_t>(set));
		std::call_once(harness.strung, [&harness, set]
		{
			for (int i = 0; i < MIDI_KEY_COUNT; ++i)
				harness.wires[static_cast<size_t>(i)] = FreeWireSolver::solve(courses::openScale(set), i, tarab::GAUGE_MM, i);
		});
		return harness.wires.at(static_cast<size_t>(midiNote));
	}

	void TarabSolver::apply(const Settings &settings, const std::string &prefix, const BodyModuleParams &params, NoteMap &map,
							const Temperament &temperament)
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
				plan.wires[i] = &wire(params.stringSet, note);
				plan.tune[i] = temperament.ratio(note);
				++plan.count;
			}
		}
		plan.play = params.isPlayed() && settings.get(prefix + tarab::PLAY_ID, 0.f) >= 0.5f;
		if (params.isPlayed() && settings.get(prefix + tarab::SWEEP_ID, 0.f) >= 0.5f)
		{
			const bool automatic = settings.get(prefix + tarab::AUTO_ID, 1.f) >= 0.5f;
			const auto gap = std::clamp(settings.get(prefix + tarab::GAP_ID, tarab::DEFAULT_GAP_MS),
				tarab::MIN_GAP_MS, tarab::MAX_GAP_MS);
			plan.sweepShare = strokeShare(plan.count);
			plan.rates = PluckSolver::sweep((automatic ? tarab::MIN_GAP_MS : gap) / 1000.0,
				(automatic ? tarab::MAX_GAP_MS : gap) / 1000.0);
		}
		if (plan.play || plan.rates.slow > 0.0)
		{
			plan.nail = PluckSolver::solve(pluck::Nail, pluck::DEFAULT_SPAN, 0);
			plan.position = params.pos;
		}
		plan.loss = params.loss;
		plan.tilt = params.tilt;
		plan.ownLoss = map.bodied();
		plan.pickup = params.pickup;
		const double db = settings[prefix + tarab::LEVEL_ID];
		plan.level = db <= -tarab::PICKUP_LIMIT_DB ? 0.0 : std::pow(10.0, db / DB_PER_AMPLITUDE_DECADE);
		plan.solo = plan.count > 0 && settings[prefix + tarab::SOLO_ID] >= 0.5f;
		// A fixed termination has zero mobility. The optional sympathetic
		// support uses the documented two-mode plate as an explicit proxy.
		if (plan.count > 0 && !map.board())
			map.soundboard = &StringBridgeSolver::guitar();
	}
}
