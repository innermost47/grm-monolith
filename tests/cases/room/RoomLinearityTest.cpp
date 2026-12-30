// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomLinearityTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/mix/OutputStage.h"
#include "core/room/RoomDSP.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/render/DryMixRenderer.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double SECONDS = 2.0;
		constexpr double REFERENCE_SCALE = 1e-4;	  // far below any nonlinearity: the linear reference
		// The room's reference is far louder than its rest threshold instead: what the sleeping room does not hear of
		// an attack played at its real level counts as an error too.
		constexpr double ROOM_REFERENCE_SCALE = 1e4;
		constexpr double MAX_ROOM_RESIDUAL_DB = -100.0; // a linear room differs only by rounding
		const std::vector<int> CHORD = {48, 55, 60, 64};

		struct Scenario
		{
			const char *label;
			int geom;
			int exciter;
			std::vector<int> notes;
		};

		using Channels = std::pair<std::vector<double>, std::vector<double>>;

		double db(double amplitude) { return 20.0 * std::log10(amplitude + 1e-300); }

		double peak(const Channels &c)
		{
			double p = 0.0;
			for (const auto *v : {&c.first, &c.second})
				for (double x : *v)
					p = std::max(p, std::abs(x));
			return p;
		}

		// Residual energy of a against b, relative to b's energy.
		double residualDb(const Channels &a, const Channels &b)
		{
			double error = 0.0, energy = 0.0;
			for (size_t i = 0; i < b.first.size(); ++i)
			{
				error += (a.first[i] - b.first[i]) * (a.first[i] - b.first[i]) + (a.second[i] - b.second[i]) * (a.second[i] - b.second[i]);
				energy += b.first[i] * b.first[i] + b.second[i] * b.second[i];
			}
			return 10.0 * std::log10(error / std::max(energy, 1e-300) + 1e-300);
		}

		Channels throughRoom(const RoomConfig &config, const Channels &in, double scale)
		{
			RoomDSP room;
			room.applyConfig(config);
			room.prepare(DEFAULT_SAMPLE_RATE);
			Channels out;
			for (size_t i = 0; i < in.first.size(); ++i)
			{
				double l, r;
				room.process(SolvedRoom::firstModule(in.first[i] * scale, in.second[i] * scale), l, r);
				out.first.push_back(l / scale);
				out.second.push_back(r / scale);
			}
			return out;
		}

		Channels throughOutputStage(const Channels &in, double gain)
		{
			OutputStage stage;
			stage.prepare(DEFAULT_SAMPLE_RATE);
			Channels out;
			for (size_t i = 0; i < in.first.size(); ++i)
			{
				double l, r;
				stage.process(in.first[i] * gain, in.second[i] * gain, l, r);
				out.first.push_back(l / gain);
				out.second.push_back(r / gain);
			}
			return out;
		}
	}

	bool RoomLinearityTest::run()
	{
		const Scenario scenarios[] = {{"plate strike chord", GEOM_PLATE, ExciterStrike, CHORD},
									  {"bell strike chord", GEOM_BELL, ExciterStrike, CHORD},
									  {"membrane strike", GEOM_MEMBRANE, ExciterStrike, {36}},
									  {"string bow chord", GEOM_STRING, ExciterBow, CHORD},
									  {"vocal tract voice", GEOM_VOCAL_TRACT, ExciterVoice, CHORD}};
		const double headroomGain = std::pow(10.0, MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE); // the room's input scale

		bool ok = true;
		for (const auto &s : scenarios)
		{
			const auto dry = DryMixRenderer::render({{"m1_geom", static_cast<float>(s.geom)}, {"m1_exciter", static_cast<float>(s.exciter)},
													 {"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}, {"m3_geom", 0.0f}, {"m4_geom", 0.0f}},
													s.notes, 1.0f, SECONDS);
			if (!dry.ok)
			{
				std::printf("    [FAIL] %-20s could not be rendered\n", s.label);
				ok = false;
				continue;
			}
			Channels in{dry.left, dry.right};
			for (auto *channel : {&in.first, &in.second})
				for (double &x : *channel)
					x *= headroomGain;
			const auto wet = throughRoom(dry.model.room, in, 1.0);
			const auto reference = throughRoom(dry.model.room, in, ROOM_REFERENCE_SCALE);
			const double roomResidual = residualDb(wet, reference);

			const double stageGain = dry.model.masterAutoGain; // master level 0 dB
			const auto stage = throughOutputStage(reference, stageGain);
			const auto stageReference = throughOutputStage(reference, stageGain * REFERENCE_SCALE);
			const double stageResidual = residualDb(stage, stageReference);

			const bool passed = roomResidual < MAX_ROOM_RESIDUAL_DB;
			ok &= passed;
			std::printf("    [%s] %-20s room in %+6.1f dBFS  room residual %+7.1f dB (need < %+.0f)"
						"  output stage: in %+6.1f dBFS, residual %+6.1f dB\n",
						passed ? "ok" : "FAIL", s.label, db(peak(in)), roomResidual, MAX_ROOM_RESIDUAL_DB,
						db(peak(reference) * stageGain), stageResidual);
		}
		return ok;
	}
}
