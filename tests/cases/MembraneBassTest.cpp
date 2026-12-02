// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/MembraneBassTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/CoreConstants.hpp"
#include "models/RenderScenario.hpp"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		constexpr double LOWPASS_HZ = 120.0;
		constexpr double MAX_LOSS_DB = 1.0;
		constexpr int NOTES[] = {24, 28, 33, 36, 40};
		// Low-frequency energy (dB) of the 0.1 engine for NOTES, measured on 02/12/2026 before CORE-3.
		constexpr double REFERENCE_DB[] = {38.55, 38.05, 38.18, 38.83, 35.77};
		// Share of that energy in the whole spectrum (low-frequency minus total, dB), same renders.
		constexpr double REFERENCE_SHARE_DB[] = {-5.19, -7.87, -8.17, -7.93, -11.57};

		// Energy (dB) below LOWPASS_HZ: second-order Butterworth low-pass applied twice (24 dB/oct).
		double lowFrequencyEnergyDb(const std::vector<float> &samples, double sampleRate)
		{
			const double w0 = 2.0 * instrument::PI * LOWPASS_HZ / sampleRate;
			const double butterworthQ = 1.0 / instrument::SQRT2;
			const double alpha = std::sin(w0) / (2.0 * butterworthQ);
			const double cosw = std::cos(w0);
			const double a0 = 1.0 + alpha;
			const double b0 = (1.0 - cosw) / 2.0 / a0, b1 = (1.0 - cosw) / a0, b2 = b0;
			const double a1 = -2.0 * cosw / a0, a2 = (1.0 - alpha) / a0;

			double z[2][2][2] = {};
			double energy = 0.0;
			const size_t frames = samples.size() / 2;
			for (size_t f = 0; f < frames; ++f)
			{
				for (int ch = 0; ch < 2; ++ch)
				{
					double x = samples[f * 2 + ch];
					for (int stage = 0; stage < 2; ++stage)
					{
						auto &s = z[ch][stage];
						const double y = b0 * x + s[0];
						s[0] = b1 * x - a1 * y + s[1];
						s[1] = b2 * x - a2 * y;
						x = y;
					}
					energy += x * x;
				}
			}
			return 10.0 * std::log10(energy + 1e-30);
		}
	}

	bool MembraneBassTest::run()
	{
		bool ok = true;
		OfflineRenderer renderer;
		for (size_t i = 0; i < sizeof(NOTES) / sizeof(NOTES[0]); ++i)
		{
			RenderScenario s;
			s.durationSeconds = 2.0;
			s.parameterOverrides = {{"m1_geom", 3.0f}, {"m2_geom", 0.0f}, {"m1_out_mix", 0.7f}};
			s.events = {ScenarioEvent::noteOn(0.0, NOTES[i], 1.0f), ScenarioEvent::noteOff(1.5, NOTES[i])};
			const auto samples = renderer.render(s);
			const double db = lowFrequencyEnergyDb(samples, s.sampleRate);
			double total = 0.0, peak = 0.0;
			for (float x : samples)
			{
				total += static_cast<double>(x) * x;
				peak = std::max(peak, static_cast<double>(std::abs(x)));
			}
			// The 0.1 engine drove its output into saturation; the 0.2 engine keeps MASTER_HEADROOM_DB of headroom.
			const double share = db - 10.0 * std::log10(total + 1e-30);
			const bool character = share >= REFERENCE_SHARE_DB[i] - MAX_LOSS_DB;
			const bool level = db >= REFERENCE_DB[i] + instrument::MASTER_HEADROOM_DB - MAX_LOSS_DB;
			const bool passed = character && level;
			ok &= passed;
			std::printf("[%s] membrane note %d: below %.0f Hz %.2f dB (0.1: %.2f dB, minus %.0f dB headroom), bass share %.2f dB (0.1: %.2f dB), peak %.3f\n",
						passed ? "PASS" : "FAIL", NOTES[i], LOWPASS_HZ, db, REFERENCE_DB[i], -instrument::MASTER_HEADROOM_DB, share, REFERENCE_SHARE_DB[i], peak);
		}
		return ok;
	}
}
