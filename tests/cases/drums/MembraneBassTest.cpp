// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/MembraneBassTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "support/measure/BandEnergy.h"
#include "support/render/DryMixRenderer.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double LOWPASS_HZ = 120.0;
		constexpr double MAX_LOSS_DB = 1.0;
		constexpr double SECONDS = 1.5;
		constexpr int NOTES[] = {24, 28, 33, 36, 40};
		// Low-frequency energy (dB) of the membrane's dry mix for NOTES, measured on 09/12/2026. The former references
		// (the 0.1 engine, 02/12/2026) were taken through its room and its saturated output, which no dry or roomed
		// render of today can be compared with; the membrane itself has not changed since (the room did). Its dry
		// bass share stays within 1.6 dB of the 0.1 engine's on every note, above it on three of five.
		constexpr double REFERENCE_DB[] = {54.17, 52.52, 50.16, 48.21, 44.58};
		// Share of that energy in the whole spectrum (low-frequency minus total, dB), same renders.
		constexpr double REFERENCE_SHARE_DB[] = {-5.68, -6.34, -7.62, -8.97, -11.72};
	}

	bool MembraneBassTest::run()
	{
		bool ok = true;
		for (size_t i = 0; i < sizeof(NOTES) / sizeof(NOTES[0]); ++i)
		{
			// The membrane's own bass, before the room: a room colours it as any room colours a drum (measured on
			// 09/12/2026, the living room takes 0.9 dB of bass share from note 24, and even the deadest 2 m room,
			// whose absorbers hardly work below 125 Hz, 1.4 dB from note 33).
			const auto dry = DryMixRenderer::render({{"m1_geom", 3.0f}, {"m2_geom", 0.0f}, {"m1_out_mix", 0.7f}}, {NOTES[i]}, 1.0f, SECONDS);
			std::vector<float> samples;
			double total = 0.0;
			for (size_t k = 0; k < dry.left.size(); ++k)
			{
				samples.push_back(static_cast<float>(dry.left[k]));
				samples.push_back(static_cast<float>(dry.right[k]));
				total += dry.left[k] * dry.left[k] + dry.right[k] * dry.right[k];
			}
			const double db = BandEnergy::db(samples, DEFAULT_SAMPLE_RATE, BandEnergy::Band::Below, LOWPASS_HZ);
			const double share = db - 10.0 * std::log10(total + 1e-30);
			const bool character = share >= REFERENCE_SHARE_DB[i] - MAX_LOSS_DB;
			const bool level = db >= REFERENCE_DB[i] - MAX_LOSS_DB;
			const bool passed = dry.ok && character && level;
			ok &= passed;
			std::printf("[%s] membrane note %d, dry: below %.0f Hz %.2f dB (reference %.2f dB), bass share %.2f dB (reference %.2f dB)\n",
						passed ? "PASS" : "FAIL", NOTES[i], LOWPASS_HZ, db, REFERENCE_DB[i], share, REFERENCE_SHARE_DB[i]);
		}
		return ok;
	}
}
