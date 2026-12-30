// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/StringSetSolver.h"
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>
#include "core/bodies/MaterialLibrary.h"
#include "core/piano/PianoConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/strings/WireLossSolver.h"
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		// A scale or a Tune that lowers the note of an open string lowers the string with it: it is not stopped on the one below.
		const double TUNED = std::exp2(0.5 / OCTAVE_SEMITONES);
	}

	int StringSetSolver::count(StringSet set)
	{
		switch (set)
		{
		case ClassicalGuitar: return courses::GUITAR_COUNT;
		case Violin: return courses::VIOLIN_COUNT;
		case WireHarp: return courses::HARP_COUNT;
		case Tanpura: return courses::TANPURA_COUNT;
		case Sitar: return courses::SITAR_COUNT;
		case Sarod: return courses::SAROD_COUNT;
		case Guzheng: return courses::GUZHENG_COUNT;
		case PianoStrings: return piano::KEY_COUNT;
		default: return 0;
		}
	}

	OpenString StringSetSolver::wire(StringSet set, int i)
	{
		using namespace courses;
		if (i < 0 || i >= count(set))
			throw std::out_of_range("Unknown string");
		switch (set)
		{
		case ClassicalGuitar:
			return {Tuning::noteFrequency(GUITAR_KEYS[i]), GUITAR_LENGTH, GUITAR_LBF[i] * POUND_FORCE};
		case Violin:
			return {Tuning::noteFrequency(VIOLIN_KEYS[i]), VIOLIN_LENGTH, VIOLIN_KGF[i] * KILOGRAM_FORCE};
		case WireHarp:
			return {HARP_HZ[i], HARP_LENGTH_MM[i] * MM, 0.0, harpGaugeMm(i) * MM, MATERIAL_BRASS};
		case Tanpura:
			return {Tuning::noteFrequency(TANPURA_KEYS[i]), TANPURA_LENGTH, 0.0, TANPURA_GAUGE_MM[i] * MM,
					i < 2 ? MATERIAL_BRASS : MATERIAL_STEEL};
		case Sitar:
			return {Tuning::noteFrequency(SITAR_KEYS[i]), SITAR_LENGTH, 0.0, SITAR_GAUGE_MM[i] * MM,
					i == SITAR_COUNT - 1 ? MATERIAL_STEEL : MATERIAL_BELL_BRONZE};
		case Sarod:
			return {Tuning::noteFrequency(SAROD_KEYS[i]), SAROD_LENGTH, 0.0, SAROD_GAUGE_MM[i] * MM, i < 2 ? MATERIAL_BELL_BRONZE : MATERIAL_STEEL};
		case Guzheng:
		{
			const double hz = Tuning::noteFrequency(GUZHENG_KEYS[i]);
			const double octaves = (GUZHENG_KEYS[i] - GUZHENG_KEYS[0]) / static_cast<double>(GUZHENG_KEYS[GUZHENG_COUNT - 1] - GUZHENG_KEYS[0]);
			const double length = GUZHENG_LONGEST * std::pow(GUZHENG_SHORTEST / GUZHENG_LONGEST, octaves);
			// Every string is wound like the lowest: the mass follows the section.
			const double gauge = GUZHENG_GAUGE_MM[i] / GUZHENG_GAUGE_MM[0];
			const double wave = 2.0 * length * hz;
			OpenString string{hz, length, GUZHENG_LINEAR_DENSITY * gauge * gauge * wave * wave};
			string.core = (GUZHENG_CORE_MM[0] + (GUZHENG_CORE_MM[1] - GUZHENG_CORE_MM[0]) * octaves) * MM;
			return string;
		}
		case PianoStrings: // one for each key, whatever the size of its course
			return {Tuning::noteFrequency(piano::FIRST_NOTE + i), piano::WIRES[static_cast<std::size_t>(i)].lengthMm * MM, piano::WIRES[static_cast<std::size_t>(i)].tensionN};
		default: throw std::invalid_argument("No open string layout");
		}
	}

	OpenString StringSetSolver::wire(StringSet set, int i, int matter)
	{
		auto string = wire(set, i);
		if (matter == courses::AS_BUILT)
			return string;
		const double wave = 2.0 * string.length * string.hz, density = MaterialLibrary::get(matter).density;
		const double mass = string.diameter > 0.0 ? MaterialLibrary::get(string.material).density * PI * string.diameter * string.diameter / 4.0
												  : string.tension / (wave * wave);
		grm::Network network;
		network.add_node("mass", mass);
		network.add_node("diameter", std::sqrt(4.0 * mass / (PI * density)));
		network.add_log("same pull", {{"mass", 1.0}}, std::log10(mass), GRM_EXACT_SIGMA_DEX);
		network.add_log("round string", {{"mass", 1.0}, {"diameter", -2.0}}, std::log10(PI * density / 4.0), GRM_EXACT_SIGMA_DEX);
		const auto solved = network.solve();
		if (!solved.converged || !(solved.cost <= 1.0))
			throw std::domain_error("Unresolved string of another matter");
		return {string.hz, string.length, 0.0, solved["diameter"], matter};
	}

	int StringSetSolver::openKey(StringSet set, int index) { return static_cast<int>(std::lround(Tuning::noteOf(wire(set, index).hz))); }

	namespace
	{
		WireLoss ownLoss(const OpenString &string)
		{
			if (!(string.diameter > 0.0))
				return {};
			const auto &matter = MaterialLibrary::get(string.material);
			const double speed = 2.0 * string.length * string.hz, mu = PI * string.diameter * string.diameter * matter.density / 4.0;
			return WireLossSolver::solve(string.diameter, matter, mu * speed * speed);
		}
	}

	const WireLoss &StringSetSolver::loss(StringSet set, int index)
	{
		static const auto table = []
		{
			std::array<std::vector<WireLoss>, StringSetCount> losses;
			for (int s = 0; s < StringSetCount; ++s)
				for (int i = 0; i < count(static_cast<StringSet>(s)); ++i)
					losses[static_cast<std::size_t>(s)].push_back(ownLoss(wire(static_cast<StringSet>(s), i)));
			return losses;
		}();
		return table.at(static_cast<std::size_t>(set)).at(static_cast<std::size_t>(index));
	}

	int StringSetSolver::select(StringSet set, double hz, int preference)
	{
		const int size = count(set);
		if (!size || !(hz > 0.0) || !std::isfinite(hz))
			return -1;
		if (preference > 0 && preference <= size)
			return preference - 1;
		// Fretted and bowed strings use the smallest available pitch interval.
		// On an open layout the closest wire in log pitch is retuned in place.
		int chosen = 0;
		for (int i = 1; i < size; ++i)
		{
			const double next = wire(set, i).hz;
			if (courses::openLayout(set) && !courses::pressedLayout(set))
			{
				if (hz * hz >= wire(set, chosen).hz * next)
					chosen = i;
			}
			else if (hz * TUNED >= next)
				chosen = i;
		}
		return chosen;
	}

	void StringSetSolver::solve(const BodyModuleParams &params, NoteMap &map)
	{
		// Separate the observed full-length wire from its speaking segment.
		// A string can be specified by either open tension or measured gauge.
		const bool built = params.matter == courses::AS_BUILT;
		std::vector<OpenString> strings;
		std::vector<WireLoss> losses;
		for (int i = 0; i < count(params.stringSet); ++i)
		{
			strings.push_back(wire(params.stringSet, i, params.matter));
			losses.push_back(built ? loss(params.stringSet, i) : ownLoss(strings.back()));
		}
		for (int k = 0; k < NOTE_MAP_SIZE; ++k)
		{
			const double hz = Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + k);
			const int index = select(params.stringSet, hz, params.stringCourse);
			const auto &ref = strings.at(static_cast<std::size_t>(index));
			const bool stopped = !courses::openLayout(params.stringSet) && hz > ref.hz;
			grm::Network network;
			network.add_node("mu", PI * params.density * DEFAULT_BODY_THICKNESS * DEFAULT_BODY_THICKNESS / 4.0);
			network.add_node("openT", ref.tension > 0.0 ? ref.tension : DEFAULT_BODY_TENSION, false, ref.tension > 0.0);
			network.add_node("diameter", DEFAULT_BODY_THICKNESS);
			network.add_node("length", ref.length, false, !stopped);
			network.add_node("tension", DEFAULT_BODY_TENSION);
			if (ref.diameter > 0.0)
			{
				const double rho = MaterialLibrary::get(ref.material).density;
				network.add_log("wire mass", {{"mu", 1.0}},
					std::log10(PI * ref.diameter * ref.diameter * rho / 4.0), GRM_EXACT_SIGMA_DEX);
			}
			network.add_log("open tuning", {{"openT", 1.0}, {"mu", -1.0}},
				2.0 * std::log10(2.0 * ref.length * ref.hz), GRM_EXACT_SIGMA_DEX);
			network.add_log("equivalent cylinder", {{"mu", 1.0}, {"diameter", -2.0}},
				std::log10(PI * params.density / 4.0), GRM_EXACT_SIGMA_DEX);
			if (stopped)
				network.add_log("stop", {{"tension", 1.0}, {"openT", -1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
			network.add_log("played tuning", {{"tension", 1.0}, {"mu", -1.0}, {"length", -2.0}},
				2.0 * std::log10(2.0 * hz), GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved string set");
			map.notes[k] = {std::log(solved["length"] / DEFAULT_BODY_SIZE),
							std::log(solved["diameter"] / DEFAULT_BODY_THICKNESS),
							std::log(solved["tension"] / DEFAULT_BODY_TENSION)};
			// B follows E d^4: only the core bends.
			if (ref.core > 0.0)
				map.notes[k].bending = std::pow(ref.core / solved["diameter"], 4.0);
			if (stopped)
				map.notes[k].open = ref.hz;
			map.notes[k].loss = losses[static_cast<std::size_t>(index)].resized(1.0, solved["tension"] / solved["openT"]);
			map.notes[k].string = index;
		}
		map.stringSet = params.stringSet;
		map.active = true;
	}
}
