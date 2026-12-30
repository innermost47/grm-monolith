// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/ChikariSolver.h"
#include <array>
#include "core/strings/FreeWireSolver.h"
#include "core/strings/PluckConstants.hpp"
#include "core/strings/PluckSolver.h"
#include "core/strings/StringSetConstants.hpp"

namespace instrument
{
	namespace
	{
		// The key a wire is as long as: its pin does not move when it is tuned elsewhere.
		int sizedAt(StringSet set, int wire) { return wire == chikari::PANCHAM ? FreeWireSolver::FULL_SCALE : courses::INSTRUMENTS[set].sa + chikari::OFFSETS[wire]; }
	}

	bool ChikariSolver::hasPancham(int raga, bool includePa) { return includePa && tarab::DEGREES[raga][chikari::PA_DEGREE] == chikari::PA_INTERVAL; }

	double ChikariSolver::length(StringSet set, int wire)
	{
		static const auto table = []
		{
			std::array<std::array<double, chikari::COUNT>, StringSetCount> lengths{};
			for (int s = 0; s < StringSetCount; ++s)
			{
				const auto set = static_cast<StringSet>(s);
				for (int i = 0; courses::hasChikari(set) && i < chikari::COUNT; ++i)
					lengths[static_cast<std::size_t>(s)][static_cast<std::size_t>(i)] =
						FreeWireSolver::solve(courses::openScale(set), courses::INSTRUMENTS[set].sa + chikari::OFFSETS[i], chikari::GAUGE_MM[i], sizedAt(set, i)).length;
			}
			return lengths;
		}();
		return table.at(static_cast<std::size_t>(set)).at(static_cast<std::size_t>(wire));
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
			map.chikari.wires[i] = FreeWireSolver::solve(courses::openScale(map.stringSet), tonic + offset, chikari::GAUGE_MM[i], sizedAt(map.stringSet, i)).tuned(temperament.ratio(tonic + offset));
		}
		if (!enabled)
			return;
		auto &plan = map.chikari;
		plan.mizrab = PluckSolver::solve(pluck::Mizrab, pluck::DEFAULT_SPAN, 0);
		plan.rates = PluckSolver::sweep(chikari::FAST_SECONDS, chikari::SLOW_SECONDS);
		plan.enabled = true;
	}
}
