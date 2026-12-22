// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/VocalTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/CoreConstants.hpp"
#include "core/PresetState.h"
#include "core/VocalSolver.h"
#include "core/exciters/VoiceExciter.h"
#include "core/topologies/VocalTractTopology.h"
#include "models/LfoTarget.hpp"
#include "models/RenderScenario.hpp"
#include "support/AllocationTracker.h"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool noisePower()
		{
			double worst = 0.0;
			for (double rate : {44100.0, 48000.0, 96000.0})
				for (double hardness : {0.0, 0.5, 1.0})
					for (int index = 1; index < vocal::AIR_COUNT; ++index)
					{
						VoiceExciter dry, wet;
						ExcitationContext c;
						c.frequency = 100.0;
						c.sampleRate = rate;
						c.hardness = hardness;
						c.vocal = VocalSolver::solve(vocal::Solo, 0);
						dry.noteOn(c);
						c.vocal = VocalSolver::solve(vocal::Solo, index);
						wet.noteOn(c);
						double voiced = 0.0, unvoiced = 0.0;
						AllocationTracker::begin();
						for (int i = 0; i < rate * 1.5; ++i)
						{
							const double periodic = dry.next({});
							const double air = wet.next({}) - periodic;
							if (i >= rate * 0.5)
							{
								voiced += periodic * periodic;
								unvoiced += air * air;
							}
						}
						if (AllocationTracker::end() || !(voiced > 0.0 && unvoiced > 0.0))
							return false;
						const double measured = 10.0 * std::log10(voiced / unvoiced);
						worst = std::max(worst, std::abs(measured - vocal::AIR_DB[index]));
					}
			std::printf("  maximum source HNR error %.3f dB at 44.1/48/96 kHz\n", worst);
			return worst < 0.5;
		}

		bool migration()
		{
			juce::XmlElement state("PARAMETERS");
			auto *param = state.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, "m1_exciter");
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(ExciterVoice));
			// Saved before the harmonic knob: its LFO-to-LFO targets sat one index lower.
			const auto target = [&state](const char *id, int value)
			{
				auto *lfo = state.createNewChildElement(APVTS_PARAM_TAG);
				lfo->setAttribute(APVTS_PARAM_ID, id);
				lfo->setAttribute(APVTS_PARAM_VALUE, value);
				return lfo;
			};
			auto *shape = target("m1_lfo_target", LfoShape);
			auto *amount = target("m1_2_lfo_target", LfoVowelAmount);
			auto *rate = target("m1_3_lfo_target", LfoHarmonic);
			auto *depth = target("m2_lfo_target", LfoHarmonic + LFOS_PER_MODULE);
			PresetState::upgrade(state);
			if (shape->getIntAttribute(APVTS_PARAM_VALUE) != LfoShape || amount->getIntAttribute(APVTS_PARAM_VALUE) != LfoVowelAmount
				|| rate->getIntAttribute(APVTS_PARAM_VALUE) != LfoRateBase || depth->getIntAttribute(APVTS_PARAM_VALUE) != LfoDepthBase)
				return false;
			auto *first = state.getChildByAttribute(APVTS_PARAM_ID, "m1_voice_style");
			auto *next = state.getChildByAttribute(APVTS_PARAM_ID, "m2_voice_style");
			if (!(first && next && first->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Legacy &&
				  next->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Choir))
				return false;
			// Saved with the harmonic knob but before the mouth size: one index lower still.
			juce::XmlElement recent("PARAMETERS");
			auto *harmonic = recent.createNewChildElement(APVTS_PARAM_TAG);
			harmonic->setAttribute(APVTS_PARAM_ID, "m1_" + juce::String(vocal::HARMONIC_ID));
			harmonic->setAttribute(APVTS_PARAM_VALUE, 8);
			auto *speed = recent.createNewChildElement(APVTS_PARAM_TAG);
			speed->setAttribute(APVTS_PARAM_ID, "m1_lfo_target");
			speed->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(LfoMouth));
			PresetState::upgrade(recent);
			if (speed->getIntAttribute(APVTS_PARAM_VALUE) != LfoRateBase)
				return false;
			first->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(vocal::Overtone));
			PresetState::upgrade(state);
			// A current sound is left as saved.
			return first->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Overtone && rate->getIntAttribute(APVTS_PARAM_VALUE) == LfoRateBase;
		}

		RenderScenario phrase(vocal::Style style, float shape)
		{
			RenderScenario s;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_VOCAL_TRACT)},
				{"m1_size", static_cast<float>(VocalTractTopology::REFERENCE_LENGTH)}, {"m1_shape", shape},
				{"m1_exciter", static_cast<float>(ExciterVoice)}, {"m1_voice_style", static_cast<float>(style)},
				{"m2_geom", 0.0f}, {"m1_out_mix", 1.0f}};
			s.events = {ScenarioEvent::noteOn(0, 45, 0.9f)};
			return s;
		}

		bool vowels()
		{
			const auto ratio = [](const RenderScenario &s)
			{
				const auto out = OfflineRenderer().render(s);
				const auto first = static_cast<std::size_t>(s.sampleRate / 2);
				return BandEnergy::db(out, s.sampleRate, BandEnergy::Band::Above, 6000.0, first)
					- BandEnergy::totalDb(out, first);
			};
			bool pass = true;
			for (float shape : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f})
			{
				const auto legacy = ratio(phrase(vocal::Legacy, shape));
				const auto choir = ratio(phrase(vocal::Choir, shape));
				std::printf("  shape %.2f >6 kHz legacy %.1f dB choir %.1f dB\n", shape, legacy, choir);
				pass &= std::isfinite(choir) && choir < legacy - 15.0;
			}
			return pass;
		}

		bool focus()
		{
			BodyModuleParams tract;
			tract.geom = GEOM_VOCAL_TRACT;
			tract.exciter = ExciterVoice;
			tract.size = VocalTractTopology::REFERENCE_LENGTH;
			tract.vocal = VocalSolver::solve(vocal::Overtone, 0);
			// Continuous: half-integer settings sit between two partials.
			for (double n = vocal::FIRST_PARTIAL; n <= vocal::LAST_PARTIAL; n += 0.5)
			{
				tract.harmonic = n;
				ModeBuffer modes;
				VocalTractTopology{}.computeModes(tract, 110.0, modes);
				if (modes.count != VocalTractTopology::FORMANT_COUNT || std::abs(modes.items[1].f - n * 110.0) > 1e-5 ||
					std::abs(modes.items[1].extraDecay - PI * vocal::FOCUS_WIDTH_HZ) > 1e-5 ||
					((std::abs(modes.items[2].f - n * 110.0) < 1e-5) != (n * 110.0 > vocal::MERGE_HZ)))
					return false;
			}
			auto s = phrase(vocal::Overtone, 0.5f);
			s.durationSeconds = 2.0;
			s.events.push_back(ScenarioEvent::parameterChange(1.0, std::string("m1_") + vocal::HARMONIC_ID, 12.0f));
			const auto out = OfflineRenderer().render(s);
			const auto db = [&](double t, int harmonic)
			{
				return BandEnergy::spectrumDb(out, s.sampleRate, t, 0.4, 110.0 * harmonic - 10.0, 110.0 * harmonic + 10.0);
			};
			const double first = db(0.5, 10) - db(0.5, 12);
			const double next = db(1.5, 12) - db(1.5, 10);
			const double drone = std::abs(db(0.5, 1) - db(1.5, 1));
			std::printf("  H10 over H12 %.1f dB, then H12 over H10 %.1f dB, drone delta %.1f dB\n", first, next, drone);
			return first > 6.0 && next > 6.0 && drone < 3.0 && db(0.5, 1) > -85.0;
		}

		// An LFO on the harmonic sweeps the focus while the note is held, as a singer's tongue does.
		bool sweep()
		{
			const auto render = [](float depth)
			{
				auto s = phrase(vocal::Overtone, 0.5f);
				s.durationSeconds = 2.0;
				s.parameterOverrides.push_back({"m1_lfo_target", static_cast<float>(LfoHarmonic)});
				s.parameterOverrides.push_back({"m1_lfo_wave", 3.0f}); // square: two settled harmonics
				s.parameterOverrides.push_back({"m1_lfo_rate", 0.5f});
				s.parameterOverrides.push_back({"m1_lfo_depth", depth});
				return OfflineRenderer().render(s);
			};
			// The square LFO holds 10 + 6 = H16 for one second, then 10 - 6 = H4.
			const auto balance = [](const std::vector<float> &out, double t)
			{
				const auto db = [&](int n) { return BandEnergy::spectrumDb(out, DEFAULT_SAMPLE_RATE, t, 0.4, 110.0 * n - 10.0, 110.0 * n + 10.0); };
				return db(16) - db(4);
			};
			const auto still = render(0.0f), swept = render(1.0f);
			const double fixed = std::abs(balance(still, 0.4) - balance(still, 1.4));
			const double moving = std::abs(balance(swept, 0.4) - balance(swept, 1.4));
			std::printf("  H16 over H4 change between the LFO halves: still %.1f dB, LFO %.1f dB\n", fixed, moving);
			return fixed < 3.0 && moving > 12.0;
		}

		// A man, a woman and a child hold the same note on the vowel of "bet": the pitch stays, the formants rise.
		bool singers()
		{
			constexpr double SECOND[SINGER_COUNT] = {1840.0, 2330.0, 2610.0}; // Peterson & Barney 1952
			bool pass = true;
			for (int who = 0; who < SINGER_COUNT; ++who)
			{
				auto s = phrase(vocal::Solo, 0.25f);
				s.parameterOverrides.push_back({"m1_voice_singer", static_cast<float>(who)});
				s.parameterOverrides.push_back({"m1_size", static_cast<float>(vocal::TRACT_LENGTHS[who])});
				const auto out = OfflineRenderer().render(s);
				const auto db = [&](double hz) { return BandEnergy::spectrumDb(out, s.sampleRate, 0.5, 0.4, hz - 150.0, hz + 150.0); };
				double peak = 0.0, loudest = -1e9;
				for (double hz = 1500.0; hz < 2900.0; hz += 20.0)
					if (const double level = db(hz); level > loudest)
					{
						loudest = level;
						peak = hz;
					}
				const double tone = BandEnergy::spectrumDb(out, s.sampleRate, 0.5, 0.4, 105.0, 115.0),
					beside = BandEnergy::spectrumDb(out, s.sampleRate, 0.5, 0.4, 135.0, 145.0);
				std::printf("  %-6s F2 heard near %.0f Hz (%.0f), fundamental %.0f dB over its side\n", vocal::SINGERS[who], peak, SECOND[who], tone - beside);
				pass &= std::abs(peak / SECOND[who] - 1.0) < 0.08 && tone - beside > 20.0;
			}
			return pass;
		}
	}

	bool VocalTest::run()
	{
		const bool source = noisePower(), older = migration(), clean = vowels(), focused = focus(), swept = sweep(), sexes = singers();
		std::printf("  source %d compatibility %d vowels %d focus %d sweep %d singers %d\n", source, older, clean, focused, swept, sexes);
		return source && older && clean && focused && swept && sexes;
	}
}
