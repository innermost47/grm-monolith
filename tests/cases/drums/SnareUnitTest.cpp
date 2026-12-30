// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/SnareUnitTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "core/bodies/MaterialLibrary.h"
#include "core/bodies/ResonatorBank.h"
#include "core/drums/SnareBed.h"
#include "models/RenderScenario.hpp"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		constexpr double RATTLE_HZ = 3000.0;
		constexpr double TAIL_START_SECONDS = 0.06;
		constexpr double TAIL_END_SECONDS = 0.5;
		constexpr double MIN_RATTLE_GAIN_DB = 6.0;
		constexpr double LISTEN_NEAR_CENTRE = 0.2, LISTEN_NEAR_RIM = 0.8;
		constexpr double UNIT_SECONDS = 0.3;
		constexpr double STRIKE_SECONDS = 0.001; // a stick's contact (half sine)
		constexpr double STRIKE_FORCE = 50.0;	 // N
		constexpr double STILL_HEAD_RATIO = 1e-6; // of the body's own peak
		constexpr double MAX_KNOB_STEP_RATIO = 2.0;
		constexpr double KNOB_START_SECONDS = 0.3;
		constexpr double KNOB_INTERVAL_SECONDS = 0.03;
		constexpr int KNOB_TURNS = 10;
		constexpr int SNARE_NOTE = 60;
		constexpr float STRIKE_VELOCITY = 0.5f; // below the output stage's knee, so the drum itself is measured
		constexpr float MASTER_LEVEL_DB = -24.0f;

		using Overrides = std::vector<std::pair<std::string, float>>;

		// A 14 in batter head (Mylar, 3000 N/m) at its own pitch, struck, with a snare unit under it.
		RenderScenario drum(float strainer, const Overrides &unit = {}, double seconds = 0.8)
		{
			RenderScenario s;
			s.durationSeconds = seconds;
			s.parameterOverrides = {{"m1_geom", 3.0f}, {"m1_material", 8.0f}, {"m1_keytrack", 0.0f}, {"m1_size", 0.356f},
									{"m1_thickness", 0.000076f}, {"m1_tension", 3000.0f}, {"m1_shape", 0.5f}, {"m1_pos", 0.35f},
									{"m1_pickup", 0.5f}, {"m1_loss", 0.004f}, {"m1_hardness", 0.85f}, {"m1_force", 6.0f},
									{"m1_out_mix", 0.3f}, {"m1_snares", strainer}, {"m2_geom", 0.0f}, {"coup_level", MASTER_LEVEL_DB}};
			for (const auto &o : unit)
				s.parameterOverrides.push_back(o);
			s.events = {ScenarioEvent::noteOn(0.0, SNARE_NOTE, STRIKE_VELOCITY), ScenarioEvent::noteOff(seconds - 0.1, SNARE_NOTE)};
			return s;
		}

		double peakOf(const std::vector<float> &x, std::size_t from = 0, std::size_t to = 0)
		{
			double peak = 0.0;
			for (std::size_t i = from; i < (to == 0 ? x.size() : std::min(to, x.size())); ++i)
				peak = std::max(peak, std::isfinite(x[i]) ? static_cast<double>(std::abs(x[i])) : HUGE_VAL);
			return peak;
		}

		// Largest change between two successive samples of the same channel, over interleaved frames [from, to).
		double largestStep(const std::vector<float> &x, std::size_t fromFrame, std::size_t toFrame)
		{
			double step = 0.0;
			for (std::size_t i = std::max<std::size_t>(fromFrame, 1) * 2; i < std::min(toFrame * 2, x.size()); ++i)
				step = std::max(step, static_cast<double>(std::abs(x[i] - x[i - 2])));
			return step;
		}

		std::vector<float> minus(const std::vector<float> &a, const std::vector<float> &b)
		{
			std::vector<float> d(a.size());
			for (std::size_t i = 0; i < a.size(); ++i)
				d[i] = a[i] - b[i];
			return d;
		}

		// The unit alone under a struck body listened to at `pickup`.
		std::vector<float> unitUnder(double pickup)
		{
			using namespace instrument;
			BodyModuleParams body;
			body.geom = GEOM_MEMBRANE;
			const MaterialProperties &mylar = MaterialLibrary::get(MATERIAL_MYLAR);
			body.density = mylar.density;
			body.young = mylar.young;
			body.poisson = mylar.poisson;
			body.keytrack = false;
			body.size = 0.356;
			body.thickness = 0.000076;
			body.tension = 3000.0;
			body.shape = 0.5;
			body.pos = 0.35;
			body.pickup = pickup;
			body.loss = 0.004;

			const double rate = DEFAULT_SAMPLE_RATE, dt = 1.0 / rate;
			ResonatorBank host;
			host.setup(body, 0.0, rate);
			SnareBed unit;
			unit.configure({0.6, SNARE_HEAD_TENSION_DEFAULT, SNARE_COUPLING_DEFAULT, SNARE_STRAND_COUNTS[SNARE_STRAND_DEFAULT_CHOICE], SNARE_LEVEL_DEFAULT}, rate);

			std::vector<float> out(static_cast<std::size_t>(UNIT_SECONDS * rate));
			for (std::size_t n = 0; n < out.size(); ++n)
			{
				const double t = n * dt;
				const double force = t < STRIKE_SECONDS ? STRIKE_FORCE * std::sin(PI * t / STRIKE_SECONDS) : 0.0;
				host.tick(force, 0.0, dt);
				out[n] = static_cast<float>(unit.tick(host.volumeDisplacement(), dt));
			}
			return out;
		}

		bool report(bool passed, const char *format, double a, double b)
		{
			std::printf("    [%s] ", passed ? "ok" : "FAIL");
			std::printf(format, a, b);
			std::printf("\n");
			return passed;
		}
	}

	bool SnareUnitTest::run()
	{
		OfflineRenderer renderer;
		bool ok = true;
		const auto rate = DEFAULT_SAMPLE_RATE;
		const auto first = static_cast<std::size_t>(TAIL_START_SECONDS * rate), last = static_cast<std::size_t>(TAIL_END_SECONDS * rate);

		const auto bare = renderer.render(drum(0.0f));
		const double barePeak = peakOf(bare);

		const Overrides extreme = {{"m1_snare_head", 6000.0f}, {"m1_snare_coupling", 1.0f}, {"m1_snare_strands", 6.0f}, {"m1_snare_level", 1.0f}};
		const double offDiff = peakOf(minus(renderer.render(drum(0.0f, extreme)), bare));
		ok &= report(offDiff == 0.0, "strainer at 0, the other settings moved: difference %.1e (need %.0f)", offDiff, 0.0);

		const double backDiff = peakOf(minus(renderer.render(drum(0.8f, {{"m1_snare_level", 0.0f}})), bare));
		ok &= report(backDiff == 0.0, "unit engaged at level 0, the body unchanged: difference %.1e (need %.0f)", backDiff, 0.0);

		const double stillDiff = peakOf(minus(renderer.render(drum(0.8f, {{"m1_snare_coupling", 0.0f}, {"m1_snare_level", 1.0f}})), bare));
		ok &= report(stillDiff < STILL_HEAD_RATIO * barePeak, "no air, the head stays still under its strands: %.1e (need < %.0e)",
					 stillDiff, STILL_HEAD_RATIO * barePeak);

		const double bareDb = BandEnergy::db(bare, rate, BandEnergy::Band::Above, RATTLE_HZ, first, last);
		for (const float strainer : {0.3f, 0.9f})
		{
			const auto wired = renderer.render(drum(strainer));
			const double gain = BandEnergy::db(wired, rate, BandEnergy::Band::Above, RATTLE_HZ, first, last) - bareDb;
			const bool rattles = std::isfinite(peakOf(wired)) && gain >= MIN_RATTLE_GAIN_DB;
			std::printf("    [%s] strainer %.1f: above %.0f Hz in the tail %+.1f dB against the body alone (need %+.0f)\n",
						rattles ? "ok" : "FAIL", strainer, RATTLE_HZ, gain, MIN_RATTLE_GAIN_DB);
			ok &= rattles;
		}

		const auto nearCentre = unitUnder(LISTEN_NEAR_CENTRE);
		const double listeningDiff = peakOf(nearCentre) > 0.0 ? peakOf(minus(nearCentre, unitUnder(LISTEN_NEAR_RIM))) : HUGE_VAL;
		ok &= report(listeningDiff == 0.0, "the body listened to elsewhere, the rattle unchanged: difference %.1e (need %.0f)", listeningDiff, 0.0);

		// The strainer flipped between eased and tight while the drum rings, against the same drum left tight.
		const double knobSeconds = KNOB_START_SECONDS + KNOB_INTERVAL_SECONDS * (KNOB_TURNS + 2);
		auto turned = drum(1.0f, {{"m1_loss", 0.0005f}}, knobSeconds + 0.2);
		for (int k = 0; k < KNOB_TURNS; ++k)
			turned.events.push_back(ScenarioEvent::parameterChange(KNOB_START_SECONDS + KNOB_INTERVAL_SECONDS * k, "m1_snares", k % 2 == 0 ? 0.2f : 1.0f));
		const auto from = static_cast<std::size_t>(KNOB_START_SECONDS * rate), to = static_cast<std::size_t>(knobSeconds * rate);
		const double turnedStep = largestStep(renderer.render(turned), from, to);
		const double heldStep = largestStep(renderer.render(drum(1.0f, {{"m1_loss", 0.0005f}}, knobSeconds + 0.2)), from, to);
		ok &= report(turnedStep < MAX_KNOB_STEP_RATIO * heldStep, "strainer turned while ringing: largest step %.2e (need < %.2e)",
					 turnedStep, MAX_KNOB_STEP_RATIO * heldStep);
		return ok;
	}
}
