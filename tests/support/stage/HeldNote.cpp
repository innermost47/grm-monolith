// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/HeldNote.h"
#include <cmath>
#include "core/bodies/NetworkSolver.h"
#include "support/measure/BandEnergy.h"
#include "support/reference/TestConstants.hpp"
#include "support/render/PresetSound.h"

namespace grmtest
{
	using namespace instrument;

	HeldNote::HeldNote() { settings.values.at("m2_geom") = GEOM_OFF; }

	void HeldNote::set(const std::string &suffix, double value) { settings.values.at("m1_" + suffix) = static_cast<float>(value); }

	void HeldNote::load(const char *preset)
	{
		for (const auto &[id, value] : PresetSound::load(preset))
			if (id.rfind("m1_", 0) == 0 && settings.values.count(id) != 0)
				settings.values.at(id) = value;
		for (const char *lfo : {"", "2_", "3_", "4_", "5_"})
			set(std::string(lfo) + "lfo_depth", 0.0);
	}

	void HeldNote::solve() { NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model); }

	void HeldNote::play(int key, double velocity)
	{
		solve();
		voice->start(*model, key, velocity, DEFAULT_SAMPLE_RATE);
	}

	void HeldNote::turn()
	{
		solve();
		voice->updateLiveParams(*model, DEFAULT_SAMPLE_RATE, 1u);
	}

	bool HeldNote::tie(int key, double velocity) { return voice->glideModule(*model, 0, key, {}, velocity); }

	HeldNote::Sound HeldNote::hear(double seconds)
	{
		Sound out(static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE));
		for (auto &sample : out)
		{
			voice->tick(*model, place);
			sample = voice->getModuleOutput(0);
		}
		return out;
	}

	HeldNote::Sound HeldNote::settle(double wheel)
	{
		hand().vibrato = wheel;
		hear(0.7);
		return hear(0.3);
	}

	double HeldNote::level(const Sound &x)
	{
		double sum = 0.0;
		for (double v : x)
			sum += v * v;
		return 10.0 * std::log10(sum / static_cast<double>(x.size()) + 1e-30);
	}

	double HeldNote::partial(const Sound &x, double hz)
	{
		double re = 0.0, im = 0.0;
		for (std::size_t i = 0; i < x.size(); ++i)
		{
			const double w = 0.5 - 0.5 * std::cos(2.0 * PI * i / x.size()), a = 2.0 * PI * hz * i / DEFAULT_SAMPLE_RATE;
			re += w * x[i] * std::cos(a);
			im += w * x[i] * std::sin(a);
		}
		return std::hypot(re, im);
	}

	double HeldNote::share(const Sound &x, double low, double high)
	{
		std::vector<float> both;
		for (double v : x)
			both.insert(both.end(), 2, static_cast<float>(v));
		const double lasts = static_cast<double>(x.size()) / DEFAULT_SAMPLE_RATE;
		return BandEnergy::spectrumDb(both, DEFAULT_SAMPLE_RATE, 0.0, lasts, low, high) - BandEnergy::spectrumDb(both, DEFAULT_SAMPLE_RATE, 0.0, lasts, 20.0, 16000.0);
	}
}
