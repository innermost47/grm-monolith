// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/bridge/BridgeTuning.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/bodies/NoteScaling.h"
#include "core/piano/PianoConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/StringTopology.h"

namespace instrument
{
	namespace
	{
		// The partials that make the pitch are those near 600 Hz, whatever the note (Dai, J. Acoust. Soc. Am. 107, 953-959, 2000).
		constexpr double DOMINANT_HZ = 600.0, DOMINANT_OCTAVES = 1.0; // how wide around it: estimate
		constexpr double HEARD_TO_HZ = 5000.0;
		constexpr double LEAST = 0.25; // of the stiffness of a partial: a body that gives way more has no pitch left
		constexpr int TURNS = 6;	   // of the peg

		// What the bridge of a body does to a push of 1 N at this pitch: the speed in step with it, and the rest over w.
		struct Mobility
		{
			double given = 0.0, held = 0.0;
			Mobility(const Soundboard &body, double w)
			{
				for (int k = 0; k < body.count; ++k)
				{
					const double own = 2.0 * PI * body.frequency[k], apart = own * own - w * w, loss = 2.0 * body.loss[k] * w;
					const double share = body.port[k] * body.port[k] / (apart * apart + loss * loss);
					given += share * loss * w;
					held += share * apart;
				}
			}
		};
	}

	void BridgeTuning::solve(const BodyModuleParams &params, NoteMap &map)
	{
		static const StringTopology topology;
		for (int key = 0; key < piano::KEY_COUNT; ++key)
		{
			const double f0 = Tuning::noteFrequency(piano::FIRST_NOTE + key);
			const auto string = NoteScaling::apply(params, map, f0);
			ModeBuffer modes;
			modes.upperHz = std::max(HEARD_TO_HZ, 1.5 * f0);
			const double coupling = string.piano.strings * 8.0 * topology.computeModes(string, f0, modes) * f0 * f0; // 2 T / L a string
			double peg = 0.0; // log
			for (int turn = 0; turn < TURNS; ++turn)
			{
				double pulled = 0.0, all = 0.0;
				for (const auto &mode : modes)
				{
					const double hz = mode.f * std::exp(peg), w = 2.0 * PI * hz;
					const Mobility bridge(map.body, w);
					const double octaves = std::log2(hz / DOMINANT_HZ) / DOMINANT_OCTAVES, sent = mode.at_e * map.body.response.at(hz);
					const double heard = sent * sent / (string.wire.rate(hz) + 0.5 * coupling * bridge.given) * std::exp(-0.5 * octaves * octaves);
					pulled += heard * 0.5 * std::log(std::max(LEAST, 1.0 - coupling * bridge.held));
					all += heard;
				}
				peg = all > 0.0 ? 0.5 * (peg - pulled / all) : 0.0; // half way: the pull changes with the peg
			}
			map.pegs[static_cast<std::size_t>(key)] = static_cast<float>(peg);
		}
	}
}
