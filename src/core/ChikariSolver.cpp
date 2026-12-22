// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ChikariSolver.h"
#include "core/SitarWireSolver.h"
#include "core/PluckConstants.hpp"
#include "core/PluckSolver.h"
#include "core/StringSetConstants.hpp"

namespace instrument
{
	void ChikariSolver::apply(NoteMap &map, int raga, int tonic, bool enabled, bool includePa, const Temperament &temperament)
	{
		map.chikari = {};
		if (!map.active || !courses::hasChikari(map.stringSet) || raga < 0 || raga >= tarab::RAGA_COUNT ||
			tonic < MIDI_NOTE_MIN || tonic > MIDI_NOTE_MAX)
			return;

		for (int i = 0; i < chikari::COUNT; ++i)
		{
			// Leave the optional drone vacant in ragas without Pa.
			if (i == chikari::PANCHAM && (!includePa || tarab::DEGREES[raga][chikari::PA_DEGREE] != chikari::PA_INTERVAL))
				continue;
			const int offset = chikari::OFFSETS[i];
			const int sizeAt = i == chikari::PANCHAM ? SitarWireSolver::FULL_SCALE : tarab::DEFAULT_SA + offset;
			map.chikari.wires[i] = SitarWireSolver::solve(tonic + offset, chikari::GAUGE_MM[i], sizeAt).tuned(temperament.ratio(tonic + offset));
		}
		if (!enabled)
			return;
		auto &plan = map.chikari;
		plan.mizrab = PluckSolver::solve(pluck::Mizrab, pluck::DEFAULT_SPAN, 0);
		plan.rates = PluckSolver::sweep(chikari::FAST_SECONDS, chikari::SLOW_SECONDS);
		plan.enabled = true;
	}
}
