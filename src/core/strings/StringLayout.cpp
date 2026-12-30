// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/StringLayout.h"
#include <cmath>
#include "core/strings/sympathetic/ChikariSolver.h"
#include "core/bodies/MaterialLibrary.h"
#include "core/piano/PianoLossSolver.h"
#include "core/strings/StringLayoutConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/strings/sympathetic/TarabSolver.h"
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/tuning/Tuning.h"

namespace instrument
{
	namespace
	{
		void place(StringSet set, int i, int count, LaidString &string)
		{
			const auto at = [&](const float *over, const float *end)
			{
				string.over = over[i];
				string.end = end[i];
			};
			switch (set)
			{
			case Sitar: return at(layout::SITAR_OVER, layout::SITAR_END);
			case Tanpura: return at(layout::TANPURA_OVER, layout::TANPURA_END);
			case Sarod: return at(layout::SAROD_OVER, layout::SAROD_END);
			default:
				const float share = count > 1 ? 2.0f * i / (count - 1.0f) - 1.0f : 0.0f;
				string.over = share * layout::EVEN[set][0];
				string.end = share * layout::EVEN[set][1];
			}
		}

		// What is seen of a string known by its tension alone: a plain one of the same mass.
		double plain(const OpenString &wire, int material)
		{
			const double speed = 2.0 * wire.length * wire.hz;
			return 2.0 * std::sqrt(wire.tension / (speed * speed * PI * MaterialLibrary::get(material).density));
		}
	}

	std::vector<LaidString> StringLayout::played(StringSet set, int matter)
	{
		std::vector<LaidString> strings;
		const int count = StringSetSolver::count(set);
		const bool built = matter == courses::AS_BUILT;
		for (int i = 0; i < count; ++i)
		{
			const auto wire = set == PianoStrings ? StringSetSolver::wire(set, i) : StringSetSolver::wire(set, i, matter);
			LaidString string;
			string.hz = wire.hz;
			string.length = wire.length;
			string.metal = wire.diameter > 0.0 ? wire.material : courses::INSTRUMENTS[set].material;
			string.diameter = wire.diameter > 0.0 ? wire.diameter : plain(wire, string.metal);
			if (set == Guzheng)
				string.stands = static_cast<float>(wire.length / courses::guzhengRail(wire.length));
			if (set == Guzheng && built)
				string.diameter = courses::GUZHENG_GAUGE_MM[i] * courses::MM;
			if (set == PianoStrings)
			{
				const int core = built ? static_cast<int>(MATERIAL_STEEL) : matter;
				const auto gauge = PianoLossSolver::gauge(i, core);
				string.diameter = gauge.whole;
				string.metal = gauge.wound() ? static_cast<int>(MATERIAL_BRASS) : core; // copper: of the metals there are, it shines like brass
			}
			if (set == ClassicalGuitar && built)
			{
				string.diameter = layout::GUITAR_GAUGE_INCH[i] * layout::INCH;
				string.metal = i < layout::GUITAR_WOUND ? MATERIAL_STEEL : MATERIAL_NYLON; // silver-plated: it shines like steel
			}
			place(set, i, count, string);
			strings.push_back(string);
		}
		return strings;
	}

	std::vector<LaidString> StringLayout::drones(StringSet set, int raga, bool includePa)
	{
		std::vector<LaidString> strings(chikari::COUNT);
		for (int i = 0; i < chikari::COUNT; ++i)
			if (i != chikari::PANCHAM || ChikariSolver::hasPancham(raga, includePa))
				strings[static_cast<std::size_t>(i)] = {Tuning::noteFrequency(courses::INSTRUMENTS[set].sa + chikari::OFFSETS[i]), ChikariSolver::length(set, i), chikari::GAUGE_MM[i] * courses::MM, MATERIAL_STEEL,
														layout::DRONES_OVER[i], layout::DRONES_END[i]};
		return strings;
	}

	std::vector<LaidString> StringLayout::sympathetic(StringSet set, int raga, int tonic, const std::vector<int> &choices)
	{
		std::vector<LaidString> strings(choices.size());
		for (std::size_t i = 0; i < choices.size(); ++i)
		{
			const int note = TarabTuning::pitch(raga, tonic, static_cast<int>(i), choices[i]);
			if (note < 0)
				continue;
			const auto &wire = TarabSolver::wire(set, note);
			const float share = choices.size() > 1 ? static_cast<float>(i) / (choices.size() - 1.0f) : 0.0f;
			const auto between = [share](const float (&ends)[2]) { return ends[0] + (ends[1] - ends[0]) * share; };
			strings[i] = {wire.hz, wire.length, tarab::GAUGE_MM * courses::MM, MATERIAL_STEEL, between(layout::SYMPATHETIC_OVER), between(layout::SYMPATHETIC_END)};
		}
		return strings;
	}
}
