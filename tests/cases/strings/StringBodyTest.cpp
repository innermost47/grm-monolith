// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/StringBodyTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <initializer_list>
#include <memory>
#include <string>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/BodyDesigns.h"
#include "core/bodies/BodySolver.h"
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/TableModes.h"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		// A round, even plate: radius 1, surface mass 1, rigidity 1.
		TablePlate disc(double poisson, double wall)
		{
			TablePlate p;
			p.across = p.along = p.surfaceMass = 1.0;
			p.bendAcross = p.bendAlong = 1.0;
			p.bendBoth = poisson;
			p.twist = 0.5 * (1.0 - poisson);
			p.wall = wall;
			return p;
		}

		bool matches(const TablePlate &plate, std::initializer_list<double> known, double tolerance)
		{
			const TableModes modes(plate);
			int k = 0;
			bool ok = true;
			for (double expected : known)
			{
				const double found = std::sqrt(modes.squared(k++));
				ok &= std::abs(found / expected - 1.0) < tolerance;
				std::printf(" %.3f (%.3f)", found, expected);
			}
			std::printf("\n");
			return ok;
		}

		// The lowest modes of the usual sizes, in Hz.
		void print(int kind)
		{
			const auto start = std::chrono::steady_clock::now();
			const auto board = BodySolver::solve(BodyDesigns::usual(kind));
			const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
			std::printf("  %s: %d modes in %.1f ms:", body::SHAPES[kind].name, board.count, ms);
			for (int k = 0; k < std::min(board.count, 8); ++k)
				std::printf(" %.0f", board.frequency[k]);
			std::printf(" Hz\n");
		}

		bool sound(const Soundboard &board)
		{
			for (int k = 0; k < board.count; ++k)
				if (!(board.frequency[k] > (k > 0 ? board.frequency[k - 1] : 0.0)) || !(board.loss[k] > 0.0) || !std::isfinite(board.port[k]) || !std::isfinite(board.pressure[k]))
					return false;
			return board.count > 0 && board.count <= board::CAPACITY;
		}

		// Pressed by a hand that never moves, the strings' end yields as much as the table and the bridge, one after the other:
		// the modes of the whole must add up to it. And however hard it is struck, it is never lighter than the bridge under it.
		bool addsUp(int kind)
		{
			const auto design = BodyDesigns::usual(kind);
			const auto board = BodySolver::solve(design);
			const auto bridge = BodySolver::bridge(design);
			double whole = 0.0, lightness = 0.0;
			for (int k = 0; k < board.count; ++k)
			{
				whole += std::pow(board.port[k] / (2.0 * PI * board.frequency[k]), 2);
				lightness += board.port[k] * board.port[k];
			}
			const TableModes table(BodySolver::plate(design));
			const auto &shape = body::bridgeOf(kind, BridgeAsBuilt);
			const double seat = body::SHAPES[kind].seat;
			const double foot = std::min(0.5 * shape.feet, 0.9 * BodySolver::plate(design).across);
			double under = 0.0;
			for (int k = 0; k < table.count(); ++k)
			{
				const auto pressed = [&](double x)
				{ return (5.0 * table.at(k, x, seat - 0.3872983346207417 * shape.foot) + 8.0 * table.at(k, x, seat) + 5.0 * table.at(k, x, seat + 0.3872983346207417 * shape.foot)) / 18.0; };
				under += std::pow(0.5 * ((1.0 + shape.lean) * pressed(foot) + (1.0 - shape.lean) * pressed(-foot)), 2) / table.squared(k);
			}
			// A plate over two feet bends as a beam: 48 E I / l^3, less towards a foot.
			const double l = shape.feet, section = shape.foot * std::pow(shape.thickness, 3) / 12.0;
			const double bends = shape.hollow ? l * l * l * std::pow(1.0 - shape.lean * shape.lean, 2) / (48.0 * shape.young * section) : 0.0;
			const double head = bridge.squared > 0.0 ? 1.0 / (1.0 / bridge.mass + bridge.top * bridge.top) : bridge.mass;
			std::printf("  %s: %.3g m/N, table %.3g and bridge %.3g; %.1f g under the strings, at least %.1f\n", body::SHAPES[kind].name, whole, under, bends, 1e3 / lightness, 1e3 * head);
			return std::abs(whole / (under + bends) - 1.0) < 0.02 && lightness * head < 1.0 + 1e-6;
		}

		double lowest(const BodyDesign &design) { return BodySolver::solve(design).frequency[0]; }

		// What any maker knows: a thicker or smaller table is higher, a domed one too, a heavier bridge or a bigger bowl lower.
		bool behaves()
		{
			const auto sitar = BodyDesigns::usual(BodySitar);
			const auto with = [&sitar](double BodyDesign::*size, double factor)
			{
				auto d = sitar;
				d.*size *= factor;
				return lowest(d);
			};
			const double usually = lowest(sitar);
			return with(&BodyDesign::thickness, 1.3) > usually && with(&BodyDesign::arch, 1.5) > usually && with(&BodyDesign::width, 1.2) < usually &&
				   with(&BodyDesign::bridge, 1.5) < usually && with(&BodyDesign::depth, 2.0) < usually;
		}

		// Two published pairs for the lowest modes of a guitar: 96 and 196 Hz, 102 and 214 Hz.
		bool guitar()
		{
			const auto board = BodySolver::solve(BodyDesigns::usual(BodyGuitar));
			std::printf("  Guitar: %.1f and %.1f Hz\n", board.frequency[0], board.frequency[1]);
			return board.frequency[0] > 0.9 * 96.0 && board.frequency[0] < 1.1 * 102.0 && board.frequency[1] > 196.0 && board.frequency[1] < 214.0;
		}

		// Every corner of the knobs is a body, for every kind.
		// Mean level (dBFS) of a string nobody plays, shaken by the one a key plucks on another module, which is not heard.
		double answers(int kind)
		{
			constexpr int ITS_OWN = 60; // a string at rest answers its own pitch, and hardly any other
			auto s = ParameterRegistry::defaults();
			for (const char *module : {"m1_", "m2_"})
			{
				s.values[std::string(module) + "geom"] = static_cast<float>(GEOM_STRING);
				s.values[std::string(module) + "exciter"] = static_cast<float>(ExciterPluck);
			}
			s.values[std::string("m1_") + body::KIND_ID] = static_cast<float>(kind);
			s.values[std::string("m1_") + "keyboard"] = 0.0f;
			s.values["m2_out_mix"] = 0.0f;
			s.values["coup_1_2"] = 0.3f;
			s.values[ROOM_ON_ID] = 0.0f;
			auto engine = std::make_unique<Engine>();
			auto model = std::make_unique<Model>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			NetworkSolver::solve(s, DEFAULT_SAMPLE_RATE, *model);
			engine->updateModel(*model);
			engine->noteOn(ITS_OWN, 0.8f);
			juce::AudioBuffer<float> buffer(RENDER_CHANNELS, static_cast<int>(DEFAULT_SAMPLE_RATE));
			buffer.clear();
			engine->render(buffer);
			return 20.0 * std::log10(buffer.getRMSLevel(0, 0, buffer.getNumSamples()) + 1e-15);
		}

		bool sympathy()
		{
			const double alone = answers(BodyNone), body = answers(BodySitar);
			std::printf("  a string that only answers: %.1f dBFS, on a body %.1f dBFS\n", alone, body);
			return alone > -70.0 && std::abs(body - alone) < 20.0;
		}

		// The hand that plucks stays where it is on the instrument while the other one shortens the string.
		bool handStays()
		{
			constexpr double AT = 0.2;
			bool ok = true;
			for (int set : {static_cast<int>(Sitar), static_cast<int>(Tanpura)})
				for (int kind : {static_cast<int>(BodyNone), static_cast<int>(BodySitar)})
				{
					auto s = ParameterRegistry::defaults();
					s.values["m1_geom"] = static_cast<float>(GEOM_STRING);
					s.values["m1_string_set"] = static_cast<float>(set);
					s.values["m1_pos"] = static_cast<float>(AT);
					s.values[std::string("m1_") + body::KIND_ID] = static_cast<float>(kind);
					auto model = std::make_unique<Model>();
					NetworkSolver::solve(s, DEFAULT_SAMPLE_RATE, *model);
					const int open = set == Sitar ? courses::SITAR_KEYS[courses::SITAR_COUNT - 1] : courses::TANPURA_KEYS[courses::TANPURA_COUNT - 1];
					const bool stays = set == Sitar && kind != BodyNone;
					for (int above : {0, 5, 12, 40})
					{
						const auto played = NoteScaling::apply(model->modules[0], model->noteMaps[0], Tuning::noteFrequency(open + above));
						const double wanted = stays ? std::min(AT * std::exp2(above / 12.0), 1.0 - AT) : AT;
						ok &= std::abs(played.pos - wanted) < 1e-6;
						if (stays)
							std::printf("  %d semitones above the open string: plucked at %.3f of what sounds\n", above, played.pos);
					}
				}
			return ok;
		}

		bool corners()
		{
			constexpr double CM = 1e-2, MM = 1e-3;
			int solved = 0;
			for (int kind = BodySitar; kind < BodyKindCount; ++kind)
				for (int corner = 0; corner < 1 << 7; ++corner)
				{
					const auto pick = [corner](int bit, double low, double high) { return corner >> bit & 1 ? high : low; };
					auto d = BodyDesigns::usual(kind);
					d.width = CM * pick(0, body::MIN_WIDTH_CM, body::MAX_WIDTH_CM);
					d.thickness = MM * pick(1, body::MIN_THICKNESS_MM, body::MAX_THICKNESS_MM);
					d.arch = MM * pick(2, 0.0, body::MAX_ARCH_MM);
					d.tension = pick(2, body::MIN_TENSION, body::MAX_TENSION);
					d.depth = CM * pick(3, body::MIN_DEPTH_CM, body::MAX_DEPTH_CM);
					d.hole = CM * pick(4, 0.0, body::MAX_HOLE_CM);
					d.seat = pick(5, -1.0, 1.0);
					d.bridge = MM * pick(6, body::MIN_BRIDGE_MM, body::MAX_BRIDGE_MM);
					solved += sound(BodySolver::solve(d));
				}
			std::printf("  %d corners\n", solved);
			return solved == (BodyKindCount - BodySitar) << 7;
		}
	}

	bool StringBodyTest::run()
	{
		bool ok = true;
		const auto check = [&](bool pass, const char *description)
		{
			std::printf("[%s] %s\n", pass ? "PASS" : "FAIL", description);
			ok &= pass;
		};
		// Leissa, Vibration of Plates (NASA SP-160), tables 2.1 and 2.2: w a^2 sqrt(rho / D).
		check(matches(disc(0.3, 1e6), {10.2158, 21.26, 21.26, 34.88, 34.88, 39.771, 51.04, 51.04, 60.82, 60.82}, 1e-3), "Glued disc");
		check(matches(disc(0.33, 0.0), {4.977, 13.94, 13.94, 25.65, 25.65, 29.76}, 2e-3), "Hinged disc");
		for (int kind = BodySitar; kind < BodyKindCount; ++kind)
		{
			print(kind);
			check(sound(BodySolver::solve(BodyDesigns::usual(kind))) && addsUp(kind), body::SHAPES[kind].name);
		}
		check(guitar(), "The two lowest modes of a guitar");
		check(behaves(), "Thicker, domed, wider, deeper, heavier");
		check(corners(), "Any size a knob can ask for");
		check(sympathy(), "A string that moves by sympathy is heard through its body");
		check(handStays(), "The plucking hand stays in place on a string that a finger stops");
		return ok;
	}
}
