// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/mix/MixerChannelsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine/Engine.h"
#include "core/mix/MixerChannels.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/mix/FaderScale.hpp"
#include "support/stage/FakeParameterSource.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		struct Heard
		{
			std::vector<float> main;
			double peaks[2] = {}; // of the two modules, once the change has settled
		};

		// A string and a plate that do not shake each other, one chord; `later` applies from the middle.
		Heard render(unsigned first, unsigned later)
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values["m1_geom"] = 1.0f;
			settings.values["m2_geom"] = 5.0f;
			settings.values["coup_1_2"] = 0.0f;
			settings.values["m1_out_mix"] = settings.values["m2_out_mix"] = 1.0f;
			instrument::Model model;
			auto engine = std::make_unique<instrument::Engine>();
			engine->setHeard(first);
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			Heard result;
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model) || !engine->updateModel(model))
				return result;
			for (int note : {48, 55, 60})
				engine->noteOn(note, 0.8f);
			const int blocks = static_cast<int>(DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
			juce::AudioBuffer<float> audio(2, RENDER_BLOCK_SIZE);
			for (int b = 0; b < blocks; ++b)
			{
				if (b == blocks / 2)
					engine->setHeard(later);
				engine->render(audio);
				result.main.insert(result.main.end(), audio.getReadPointer(0), audio.getReadPointer(0) + RENDER_BLOCK_SIZE);
				if (b >= blocks * 3 / 4)
					for (int m = 0; m < 2; ++m)
						result.peaks[m] = std::max(result.peaks[m], static_cast<double>(engine->getModulePeakL(m)));
			}
			return result;
		}

		double steepest(const std::vector<float> &x, std::size_t from, std::size_t to)
		{
			double step = 0.0;
			for (std::size_t i = from + 1; i < to; ++i)
				step = std::max(step, static_cast<double>(std::abs(x[i] - x[i - 1])));
			return step;
		}
	}

	bool MixerChannelsTest::run()
	{
		using instrument::MixerChannels;
		FakeParameterSource source;
		const MixerChannels channels(source);
		bool ok = channels.heard() == MixerChannels::ALL;
		source.set("m2_mute", 1.0f);
		ok &= channels.heard() == (MixerChannels::ALL & ~2u);
		source.set("m1_solo", 1.0f);
		source.set("m2_solo", 1.0f);
		ok &= channels.heard() == 1u; // a mute wins over its solo
		source.set("m2_mute", 0.0f);
		ok &= channels.heard() == 3u;
		std::printf("  mutes and solos: %d\n", ok);

		const auto open = render(MixerChannels::ALL, MixerChannels::ALL), cut = render(MixerChannels::ALL, MixerChannels::ALL & ~1u);
		const auto half = static_cast<std::size_t>(DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE) / 2 * RENDER_BLOCK_SIZE; // where the mute falls
		const bool before = open.main.size() == cut.main.size() && std::equal(open.main.begin(), open.main.begin() + static_cast<std::ptrdiff_t>(half), cut.main.begin());
		const double usual = steepest(open.main, half / 2, half), atCut = steepest(cut.main, half - 1, half + half / 2);
		std::printf("  peaks open %.2e %.2e, string muted %.2e %.2e; steepest step %.2e, at the mute %.2e\n", open.peaks[0], open.peaks[1], cut.peaks[0], cut.peaks[1], usual, atCut);
		ok &= before && open.peaks[0] > 1e-4 && cut.peaks[0] < 1e-6 && cut.peaks[1] > 1e-4 && atCut <= 1.1 * usual;

		bool scale = true;
		for (const double top : {0.0, 12.0})
		{
			const instrument::FaderScale law{top};
			for (const double db : {-60.0, -20.0, -6.0, 0.0})
				scale &= std::abs(law.dbAt(law.shareOfDb(db)) - db) < 1e-9;
			scale &= law.shareOfDb(top) == 1.0 && law.shareOfGain(0.0) == 0.0 && law.shareOfDb(top - 12.0) > 0.6;
		}
		std::printf("  scale of the fader: %d\n", scale);
		return ok && scale;
	}
}
