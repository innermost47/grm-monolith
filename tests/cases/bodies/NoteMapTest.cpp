// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/bodies/NoteMapTest.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteMapSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "support/reference/TestBodies.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double GRID_TOLERANCE_CENTS = 0.01;	// on the solved semitones
		constexpr double BETWEEN_TOLERANCE_CENTS = 1.0; // halfway between them (interpolated)
		constexpr double EXPONENT_TOLERANCE = 1e-6;
		constexpr int LOWER_NOTE = 48; // C3
		constexpr int UPPER_NOTE = 60; // C4
		constexpr double MIN_STEEL_HEAD_AT_C4 = 0.05; // m: a head that pushes air, not the 9 mm of the old keytrack
		constexpr double MAX_SOLVE_SECONDS = 0.05;	   // four keytracked modules re-solved on the solver thread, the room designed

		struct Case
		{
			const char *label;
			int geom;
			int material;
		};

		constexpr Case CASES[] = {
			{"string", GEOM_STRING, MATERIAL_STEEL},		  {"bar", GEOM_BAR, MATERIAL_ROSEWOOD},
			{"membrane", GEOM_MEMBRANE, MATERIAL_MYLAR},	  {"bell", GEOM_BELL, MATERIAL_BELL_BRONZE},
			{"plate", GEOM_PLATE, MATERIAL_STEEL},			  {"open tube", GEOM_OPEN_TUBE, MATERIAL_STEEL},
			{"closed tube", GEOM_CLOSED_TUBE, MATERIAL_STEEL}, {"cone", GEOM_CONE, MATERIAL_BRASS}};

		struct Exponents
		{
			double size, thickness, tension;
		};

		const BodyScale &at(const NoteMap &map, int midiNote)
		{
			return map.notes[midiNote - NOTE_MAP_LOWEST_NOTE];
		}

		// x ~ f^exponent between C3 and C4, for every dimension.
		Exponents exponents(const NoteMap &map)
		{
			const BodyScale &a = at(map, LOWER_NOTE), &b = at(map, UPPER_NOTE);
			const double octaves = std::log(2.0) * (UPPER_NOTE - LOWER_NOTE) / SEMITONES_PER_OCTAVE;
			return {(b.logSize - a.logSize) / octaves, (b.logThickness - a.logThickness) / octaves,
					(b.logTension - a.logTension) / octaves};
		}

		double centsOff(const Topology &topology, const BodyModuleParams &p, const NoteMap &map, double midiNote)
		{
			const double f = Tuning::noteFrequency(midiNote);
			const double played = topology.fundamental(NoteScaling::apply(p, map, f));
			return std::abs(CENTS_PER_OCTAVE * std::log2(played / f));
		}

		bool report(bool ok, const char *what)
		{
			std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
			return ok;
		}

		bool near(double value, double expected)
		{
			return std::abs(value - expected) < EXPONENT_TOLERANCE;
		}

		// Every body plays every note: on the solved semitones and between them.
		bool lawHolds()
		{
			bool ok = true;
			for (const auto &c : CASES)
			{
				const auto p = TestBodies::make(c.geom, c.material);
				const Topology &topology = *TopologyRegistry::forGeometry(c.geom);
				NoteMap map;
				NoteMapSolver::solve(topology, p, map);
				double grid = 0.0, between = 0.0;
				for (int n = MIDI_NOTE_MIN; n <= MIDI_NOTE_MAX; ++n)
				{
					grid = std::fmax(grid, centsOff(topology, p, map, n));
					if (n < MIDI_NOTE_MAX)
						between = std::fmax(between, centsOff(topology, p, map, n + 0.5));
				}
				const bool caseOk = grid < GRID_TOLERANCE_CENTS && between < BETWEEN_TOLERANCE_CENTS;
				std::printf("[%s] %-12s plays MIDI 0-127: %.1e cents on the semitones, %.1e between\n", caseOk ? "PASS" : "FAIL",
							c.label, grid, between);
				ok &= caseOk;
			}
			return ok;
		}

		Exponents solvedExponents(int geom, int material)
		{
			NoteMap map;
			NoteMapSolver::solve(*TopologyRegistry::forGeometry(geom), TestBodies::make(geom, material), map);
			return exponents(map);
		}

		// Each family as measured; the unmeasured plate keeps the old behaviour (only its size follows the note).
		bool familiesFollowed()
		{
			bool ok = true;
			char line[256];

			const Exponents s = solvedExponents(GEOM_STRING, MATERIAL_STEEL);
			const double perOctave = std::pow(2.0, -s.size);
			std::snprintf(line, sizeof line, "string as a piano: length x%.3f per octave down (1.88-1.94), tension x%.3f, diameter ~ f^%.3f (longer strings thicker)",
						  perOctave, std::pow(2.0, s.tension), s.thickness);
			ok &= report(perOctave >= 1.88 && perOctave <= 1.94 && near(s.tension, 0.0) && s.thickness < 0.0, line);

			const Exponents m = solvedExponents(GEOM_MEMBRANE, MATERIAL_MYLAR);
			std::snprintf(line, sizeof line, "membrane as timpani: diameter ~ f^%.3f, head tension ~ f^%.3f (rises with the note), film kept",
						  m.size, m.tension);
			ok &= report(near(m.size, SCALING_MEMBRANE_SIZE_EXPONENT) && m.tension > 0.0 && near(m.thickness, 0.0), line);

			for (int geom : {GEOM_OPEN_TUBE, GEOM_CLOSED_TUBE})
			{
				const Exponents t = solvedExponents(geom, MATERIAL_STEEL);
				const double halving = -SEMITONES_PER_OCTAVE / t.thickness;
				std::snprintf(line, sizeof line, "%s tube as an organ rank: bore halves in %.2f semitones (Toepfer: 16-17)",
							  geom == GEOM_OPEN_TUBE ? "open" : "closed", halving);
				ok &= report(halving >= 16.0 && halving <= 17.0, line);
			}

			const Exponents c = solvedExponents(GEOM_CONE, MATERIAL_BRASS);
			std::snprintf(line, sizeof line, "cone as a saxophone: bore ~ f^%.3f", c.thickness);
			ok &= report(near(c.thickness, SCALING_CONE_BORE_EXPONENT), line);

			const Exponents b = solvedExponents(GEOM_BELL, MATERIAL_BELL_BRONZE);
			std::snprintf(line, sizeof line, "bell of similar profiles: diameter ~ f^%.3f, wall ~ f^%.3f", b.size, b.thickness);
			ok &= report(near(b.size, SCALING_BELL_EXPONENT) && near(b.thickness, SCALING_BELL_EXPONENT), line);

			const Exponents p = solvedExponents(GEOM_PLATE, MATERIAL_STEEL);
			std::snprintf(line, sizeof line, "plate (no measured family): size ~ f^%.3f, thickness kept, as before", p.size);
			ok &= report(near(p.size, -0.5) && near(p.thickness, 0.0), line);
			return ok;
		}

		// The measured bars are undercut, the modelled bar is not: neither the family nor the law can give way
		// alone, the network shares the gap by the family's spreads.
		bool barReconciled()
		{
			const Exponents b = solvedExponents(GEOM_BAR, MATERIAL_ROSEWOOD);
			const bool lawKept = near(b.thickness - 2.0 * b.size, 1.0);
			const bool between = b.size < SCALING_BAR_SIZE_EXPONENT && b.size > -0.5 && b.thickness > SCALING_BAR_THICKNESS_EXPONENT;
			char line[256];
			std::snprintf(line, sizeof line, "bar reconciled: length ~ f^%.3f (measured %.3f, uniform law alone -0.5), thickness ~ f^%.3f (measured %.3f)",
						  b.size, SCALING_BAR_SIZE_EXPONENT, b.thickness, SCALING_BAR_THICKNESS_EXPONENT);
			return report(lawKept && between, line);
		}

		// The default steel head at C4: the old keytrack shrank it to a few millimetres.
		bool steelHeadPushesAir()
		{
			const auto p = TestBodies::make(GEOM_MEMBRANE, MATERIAL_STEEL);
			const Topology &topology = *TopologyRegistry::forGeometry(GEOM_MEMBRANE);
			NoteMap map;
			NoteMapSolver::solve(topology, p, map);
			const double c4 = Tuning::noteFrequency(UPPER_NOTE);
			const double before = p.size * topology.fundamental(p) / c4; // size alone followed the note
			const auto body = NoteScaling::apply(p, map, c4);
			char line[256];
			std::snprintf(line, sizeof line, "steel head at C4: %.1f cm across at %.0f N/m (old keytrack: %.1f cm at %.0f N/m)",
						  100.0 * body.size, body.tension, 100.0 * before, p.tension);
			return report(body.size >= MIN_STEEL_HEAD_AT_C4, line);
		}

		bool solvedInTime()
		{
			auto settings = ParameterRegistry::defaults();
			const int geoms[NUM_MODULES] = {GEOM_STRING, GEOM_MEMBRANE, GEOM_BAR, GEOM_CONE};
			for (int i = 0; i < NUM_MODULES; ++i)
				settings.values[ParameterRegistry::modulePrefix(i) + "geom"] = static_cast<float>(geoms[i]);

			// As on the solver thread when a module's knob turns: the room is already designed (RoomDesignCache).
			Model model;
			RoomDesignCache roomCache;
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model, &roomCache);
			settings.values[ParameterRegistry::modulePrefix(0) + "loss"] = 0.01f;
			const auto start = std::chrono::steady_clock::now();
			const bool solved = NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model, &roomCache);
			const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
			bool active = true;
			for (const auto &map : model.noteMaps)
				active &= map.active;
			char line[256];
			std::snprintf(line, sizeof line, "four keytracked modules solved in %.1f ms (need < %.0f ms)", 1000.0 * seconds,
						  1000.0 * MAX_SOLVE_SECONDS);
			return report(solved && active && seconds < MAX_SOLVE_SECONDS, line);
		}
	}

	bool NoteMapTest::run()
	{
		bool ok = lawHolds();
		ok &= familiesFollowed();
		ok &= barReconciled();
		ok &= steelHeadPushesAir();
		ok &= solvedInTime();
		return ok;
	}
}
