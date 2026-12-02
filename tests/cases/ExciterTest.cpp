// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ExciterTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/MaterialLibrary.h"
#include "core/ResonatorBank.h"
#include "core/exciters/ExciterRack.h"
#include "models/ExciterType.hpp"
#include "support/PitchDetector.h"

namespace grmtest
{
	namespace
	{
		struct Note
		{
			int geom;
			int material;
			int exciter;
			double frequency;
			double holdSeconds;
			double totalSeconds;
			double shape = 0.0;
			double size = 0.65;
			double loss = 5e-4;
			double thickness = 0.0;
			double tension = 80.0;
		};

		instrument::BodyModuleParams bodyOf(const Note &n)
		{
			instrument::BodyModuleParams p;
			p.geom = n.geom;
			p.material = n.material;
			p.shape = n.shape;
			p.size = n.size;
			p.thickness = n.thickness > 0.0 ? n.thickness : ((n.geom == instrument::GEOM_OPEN_TUBE || n.geom == instrument::GEOM_CLOSED_TUBE) ? 0.008 : 0.001);
			p.loss = n.loss;
			p.tension = n.tension;
			const auto &m = instrument::MaterialLibrary::get(p.material);
			p.density = m.density;
			p.young = m.young;
			p.poisson = m.poisson;
			return p;
		}

		// Plays one note on one body; returns the listening-point output.
		std::vector<double> play(const Note &n, double sampleRate)
		{
			const auto p = bodyOf(n);
			instrument::ResonatorBank bank;
			bank.setup(p, n.frequency, sampleRate, false);

			instrument::ExcitationContext c;
			c.sampleRate = sampleRate;
			c.frequency = n.frequency;
			c.velocity = 0.9;
			c.force = p.force;
			c.hardness = p.hardness;
			c.modalMass = bank.getMass();
			c.damping = bank.getLowestDamping();
			c.coupling = bank.getLowestDriveCoupling();

			instrument::ExciterRack rack;
			rack.noteOn(n.exciter, c);

			const double dt = 1.0 / sampleRate;
			const int total = static_cast<int>(n.totalSeconds * sampleRate);
			const int hold = static_cast<int>(n.holdSeconds * sampleRate);
			std::vector<double> out(static_cast<size_t>(total));
			for (int i = 0; i < total; ++i)
			{
				if (i == hold)
					rack.noteOff();
				out[static_cast<size_t>(i)] = bank.tick(rack.next(bank.drivePoint(dt)), 0.0, dt);
			}
			return out;
		}

		std::vector<double> slice(const std::vector<double> &x, double sampleRate, double from, double to)
		{
			const auto a = static_cast<size_t>(from * sampleRate), b = std::min(x.size(), static_cast<size_t>(to * sampleRate));
			return std::vector<double>(x.begin() + static_cast<long>(a), x.begin() + static_cast<long>(b));
		}

		double rmsDb(const std::vector<double> &x)
		{
			double e = 0.0;
			for (double v : x)
				e += v * v;
			return 10.0 * std::log10(e / std::max<size_t>(1, x.size()) + 1e-30);
		}

		// Energy (dB) of x in [lo, hi] Hz by a direct DFT on a coarse grid.
		double bandDb(const std::vector<double> &x, double sampleRate, double lo, double hi)
		{
			double e = 0.0;
			for (double f = lo; f <= hi; f += 10.0)
			{
				double re = 0.0, im = 0.0;
				for (size_t i = 0; i < x.size(); ++i)
				{
					re += x[i] * std::cos(2.0 * instrument::PI * f * i / sampleRate);
					im -= x[i] * std::sin(2.0 * instrument::PI * f * i / sampleRate);
				}
				e += re * re + im * im;
			}
			return 10.0 * std::log10(e + 1e-30);
		}

		double centroid(const std::vector<double> &x, double sampleRate)
		{
			double weighted = 0.0, total = 0.0;
			for (double f = 50.0; f <= 5000.0; f += 25.0)
			{
				double re = 0.0, im = 0.0;
				for (size_t i = 0; i < x.size(); ++i)
				{
					re += x[i] * std::cos(2.0 * instrument::PI * f * i / sampleRate);
					im -= x[i] * std::sin(2.0 * instrument::PI * f * i / sampleRate);
				}
				const double p = re * re + im * im;
				weighted += f * p;
				total += p;
			}
			return weighted / (total + 1e-30);
		}

		bool expect(bool condition, const char *format, double a, double b = 0.0, double c = 0.0)
		{
			std::printf("[%s] ", condition ? "PASS" : "FAIL");
			std::printf(format, a, b, c);
			std::printf("\n");
			return condition;
		}

		// A released body may ring on freely; the exciter must have stopped driving it.
		constexpr double MIN_RELEASE_DROP_DB = 20.0;

		// A self-sustained exciter: speaks at the body's pitch while held, stops driving after release.
		bool sustains(const char *label, const Note &n, double pitchTolerance)
		{
			constexpr double SR = 48000.0;
			const auto out = play(n, SR);
			const auto held = slice(out, SR, n.holdSeconds - 0.5, n.holdSeconds);
			const auto after = slice(out, SR, n.totalSeconds - 0.3, n.totalSeconds);
			const double pitch = PitchDetector::detect(held, SR, n.frequency);
			const double sustain = rmsDb(held);
			const double decay = sustain - rmsDb(after);
			std::printf("      %s: sustain %.1f dB, pitch %.1f Hz (body %.1f Hz), %.1f dB down after release\n", label, sustain, pitch, n.frequency, decay);
			return std::isfinite(sustain) && sustain > -200.0 && std::abs(pitch / n.frequency - 1.0) <= pitchTolerance && decay >= MIN_RELEASE_DROP_DB;
		}
	}

	bool ExciterTest::run()
	{
		using namespace instrument;
		bool ok = true;

		// Strikes and plucks are sample-rate independent.
		for (int exciter : {ExciterStrike, ExciterPluck})
		{
			const Note n{GEOM_STRING, MATERIAL_STEEL, exciter, 220.0, 0.5, 0.5};
			double level[3], bright[3];
			const double rates[3] = {44100.0, 48000.0, 96000.0};
			for (int r = 0; r < 3; ++r)
			{
				const auto x = slice(play(n, rates[r]), rates[r], 0.0, 0.25);
				level[r] = rmsDb(x);
				bright[r] = centroid(x, rates[r]);
			}
			const double levelSpread = std::max({level[0], level[1], level[2]}) - std::min({level[0], level[1], level[2]});
			const double brightSpread = (std::max({bright[0], bright[1], bright[2]}) - std::min({bright[0], bright[1], bright[2]})) / bright[1];
			ok &= expect(levelSpread <= 1.0 && brightSpread <= 0.05, exciter == ExciterStrike
																		 ? "strike at 44.1/48/96 kHz: level within %.2f dB, centroid within %.1f %%"
																		 : "pluck at 44.1/48/96 kHz: level within %.2f dB, centroid within %.1f %%",
						 levelSpread, 100.0 * brightSpread);
		}

		ok &= expect(sustains("bowed nylon string (0.8 mm, 50 N)", {GEOM_STRING, MATERIAL_NYLON, ExciterBow, 196.0, 1.5, 2.5, 0.0, 0.65, 5e-4, 0.0008, 50.0}, 0.03), "bow sustains a string at its pitch and stops on release", 0.0);
		ok &= expect(sustains("reed on a closed tube", {GEOM_CLOSED_TUBE, MATERIAL_STEEL, ExciterReed, 147.0, 1.5, 2.5}, 0.03), "reed sustains a closed tube at its pitch and stops on release", 0.0);
		ok &= expect(sustains("lips on a cone (didgeridoo taper)", {GEOM_CONE, MATERIAL_STEEL, ExciterReed, 73.0, 1.5, 2.5, 0.33, 1.3, 5e-4, 0.045}, 0.03), "lips sustain a cone at its pitch and stop on release", 0.0);
		ok &= expect(sustains("jet on an open tube", {GEOM_OPEN_TUBE, MATERIAL_STEEL, ExciterBlow, 440.0, 1.5, 2.5}, 0.03), "jet sustains an open tube at its pitch and stops on release", 0.0);

		{
			constexpr double SR = 48000.0;
			const Note n{GEOM_VOCAL_TRACT, MATERIAL_STEEL, ExciterVoice, 110.0, 1.5, 2.5, 0.0, 0.17};
			const auto out = play(n, SR);
			const auto held = slice(out, SR, 0.8, 1.3);
			const double pitch = PitchDetector::detect(held, SR, n.frequency);
			const double f1 = bandDb(held, SR, 650.0, 810.0), between = bandDb(held, SR, 1500.0, 1660.0);
			ok &= expect(std::abs(pitch / n.frequency - 1.0) <= 0.03 && f1 > between + 6.0,
						 "voice /a/ sings at %.1f Hz with its F1 region %.1f dB above the trough between F2 and F3", pitch, f1 - between);
		}

		{
			constexpr double SR = 48000.0;
			const Note n{GEOM_PLATE, MATERIAL_ALUMINIUM, ExciterShake, 400.0, 0.5, 1.5, 0.0, 0.65, 0.01};
			const auto out = play(n, SR);
			const double shaking = rmsDb(slice(out, SR, 0.0, 0.5));
			const double after = rmsDb(slice(out, SR, 1.2, 1.5));
			bool finite = true;
			for (double v : out)
				finite &= std::isfinite(v);
			ok &= expect(finite && shaking > -200.0 && shaking - after >= 20.0, "shaker rattles (%.1f dB) and dies %.1f dB down after release", shaking, shaking - after);
		}

		return ok;
	}
}
