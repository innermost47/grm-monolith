// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomReverbTimeTest.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/room/absorption/AirAbsorption.h"
#include "core/room/RoomDSP.h"
#include "core/room/RoomGeometry.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double MAX_ERROR = 0.10; // relative, 10 %
		constexpr double SIZES[] = {2.0, 8.0, 50.0};
		// Sabine holds for moderate absorption; the room materials stay below about 0.75 (curtains, carpets).
		constexpr double ABSORPTIONS[] = {0.05, 0.25, 0.5};
		constexpr double BANDS_HZ[] = {125.0, 1000.0, 4000.0, 8000.0};
		constexpr double FIT_FROM_DB = -5.0; // T30: the decay from -5 to -35 dB, times two (ISO 3382-1)
		constexpr double FIT_TO_DB = -35.0;
		constexpr double LENGTH_IN_REVERB_TIMES = 1.5;

		// No band filter: its ringing lengthens short decays (Jacobsen & Rindel, J. Sound Vib. 117, 1987) and, in a
		// large room with few modes per band, its skirts let the neighbouring bands into the measurement (measured on
		// 08/12/2026: the 50 m room at 125 Hz read 0.96 to 4.1 s for 3.1 s depending on the filter). A sine excites
		// the room's modes around its frequency; once it stops they decay freely, at the room's rate there (all the
		// network's modes decay alike when every line loses what its length takes, Jot & Chaigne 1991). One sine
		// excites only a few modes, whose beats scatter its T30 (measured on 09/12/2026: 10.9 % with 5 sines, 4.5 %
		// with 25, in the 50 m room at 1 kHz): the sines spread across a third of an octave play together, their
		// decays add up in the linear room, so one run averages them all. Schroeder's phases keep their sum's crest
		// low (M. R. Schroeder, "Synthesis of low-peak-factor signals", IEEE Trans. Inf. Theory 16(1), 1970).
		constexpr int SINES_PER_BAND = 32;
		constexpr double SINE_SPREAD_OCTAVES = 1.0 / 3.0;
		constexpr double EXCITATION_SECONDS = 2.0;

		// The room's free decay (left channel) after the band's sines around `centreHz` stop.
		std::vector<double> freeDecay(const instrument::RoomConfig &config, double centreHz, double seconds)
		{
			double frequencies[SINES_PER_BAND], phases[SINES_PER_BAND];
			for (int k = 0; k < SINES_PER_BAND; ++k)
			{
				frequencies[k] = centreHz * std::pow(2.0, SINE_SPREAD_OCTAVES * (static_cast<double>(k) / (SINES_PER_BAND - 1) - 0.5));
				phases[k] = instrument::PI * k * k / SINES_PER_BAND;
			}
			instrument::RoomDSP room;
			room.applyConfig(config);
			room.prepare(DEFAULT_SAMPLE_RATE);
			const int excitation = static_cast<int>(EXCITATION_SECONDS * DEFAULT_SAMPLE_RATE);
			const int decay = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
			std::vector<double> h;
			h.reserve(static_cast<size_t>(decay));
			for (int i = 0; i < excitation + decay; ++i)
			{
				double x = 0.0;
				for (int k = 0; i < excitation && k < SINES_PER_BAND; ++k)
					x += std::sin(2.0 * instrument::PI * frequencies[k] * i / DEFAULT_SAMPLE_RATE + phases[k]);
				double l, r;
				room.process(SolvedRoom::firstModule(x, x), l, r);
				if (i >= excitation)
					h.push_back(l);
			}
			return h;
		}

		// Schroeder backward integration, then a least-squares line through the decay between the fit levels.
		double t30(const std::vector<double> &h)
		{
			std::vector<double> decay(h.size());
			double tail = 0.0;
			for (size_t i = h.size(); i-- > 0;)
			{
				tail += h[i] * h[i];
				decay[i] = tail;
			}
			double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
			int count = 0;
			for (size_t i = 0; i < decay.size(); ++i)
			{
				const double db = 10.0 * std::log10(decay[i] / decay[0] + 1e-300);
				if (db > FIT_FROM_DB || db < FIT_TO_DB)
					continue;
				const double t = static_cast<double>(i) / DEFAULT_SAMPLE_RATE;
				sx += t;
				sy += db;
				sxx += t * t;
				sxy += t * db;
				++count;
			}
			const double slope = (count * sxy - sx * sy) / (count * sxx - sx * sx); // dB per second
			return -60.0 / slope;
		}
	}

	bool RoomReverbTimeTest::run()
	{
		bool ok = true;
		for (double absorption : ABSORPTIONS)
		{
			for (double size : SIZES)
			{
				const instrument::RoomGeometry geometry(size);
				auto config = SolvedRoom::lateOnly(SolvedRoom::make(size, absorption));
				for (double bandHz : BANDS_HZ)
				{
					const double target = geometry.sabineReverbTime(absorption, instrument::AirAbsorption::intensityCoefficient(bandHz));
					const double measured = t30(freeDecay(config, bandHz, LENGTH_IN_REVERB_TIMES * target + 0.2));
					const double error = std::abs(measured / target - 1.0);
					const bool passed = error <= MAX_ERROR;
					ok &= passed;
					std::printf("    [%s] room %4.0f m, absorption %.2f, %5.0f Hz: T30 %.3f s, Sabine + air %.3f s (error %4.1f %%, need <= %.0f %%)\n",
								passed ? "ok" : "FAIL", size, absorption, bandHz, measured, target, 100.0 * error, 100.0 * MAX_ERROR);
				}
			}
		}
		return ok;
	}
}
