// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ChikariSolver.h"
#include <array>
#include "core/SitarWireSolver.h"
#include "core/PluckConstants.hpp"
#include "core/PluckSolver.h"
#include "core/StringSetConstants.hpp"

namespace instrument
{
	namespace
	{
		// The key a wire is as long as: its pin does not move when it is tuned elsewhere.
		int sizedAt(int wire) { return wire == chikari::PANCHAM ? SitarWireSolver::FULL_SCALE : tarab::DEFAULT_SA + chikari::OFFSETS[wire]; }
	}

	bool ChikariSolver::hasPancham(int raga, bool includePa) { return includePa && tarab::DEGREES[raga][chikari::PA_DEGREE] == chikari::PA_INTERVAL; }

	double ChikariSolver::length(int wire)
	{
		static const auto table = []
		{
			std::array<double, chikari::COUNT> lengths{};
			for (int i = 0; i < chikari::COUNT; ++i)
				lengths[static_cast<std::size_t>(i)] = SitarWireSolver::solve(tarab::DEFAULT_SA + chikari::OFFSETS[i], chikari::GAUGE_MM[i], sizedAt(i)).length;
			return lengths;
		}();
		return table.at(static_cast<std::size_t>(wire));
	}

	void ChikariSolver::apply(NoteMap &map, int raga, int tonic, bool enabled, bool includePa, const Temperament &temperament)
	{
		map.chikari = {};
		if (!map.active || !courses::hasChikari(map.stringSet) || raga < 0 || raga >= tarab::RAGA_COUNT ||
			tonic < MIDI_NOTE_MIN || tonic > MIDI_NOTE_MAX)
			return;

		for (int i = 0; i < chikari::COUNT; ++i)
		{
			if (i == chikari::PANCHAM && !hasPancham(raga, includePa))
				continue;
			const int offset = chikari::OFFSETS[i];
			map.chikari.wires[i] = SitarWireSolver::solve(tonic + offset, chikari::GAUGE_MM[i], sizedAt(i)).tuned(temperament.ratio(tonic + offset));
		}
		if (!enabled)
			return;
		auto &plan = map.chikari;
		plan.mizrab = PluckSolver::solve(pluck::Mizrab, pluck::DEFAULT_SPAN, 0);
		plan.rates = PluckSolver::sweep(chikari::FAST_SECONDS, chikari::SLOW_SECONDS);
		plan.enabled = true;
	}
}
