// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/TractLengthTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double EACH = 0.1;	   // s, what is listened to at a time
		constexpr double LEAST = 1e-5;	   // of full scale: under that, there is nobody
		constexpr double ATTACK = 0.4;	   // s, before anyone is asked to be there
		constexpr float REPORTED = 0.05f;  // m, where it was found

		struct Heard
		{
			double least = 1e9, most = 0.0, emptyAt = -1.0;
			bool finite = true;
			bool there() const { return finite && least > LEAST; }
		};

		// Alone, so that a silence is that of the voice, or of everyone.
		Heard listen(RenderScenario s, double until)
		{
			const auto out = OfflineRenderer().render(s);
			Heard heard;
			const auto length = static_cast<std::size_t>(EACH * s.sampleRate) * 2;
			for (auto from = static_cast<std::size_t>(ATTACK * s.sampleRate) * 2; from + length <= std::min(out.size(), static_cast<std::size_t>(until * s.sampleRate) * 2); from += length)
			{
				double sum = 0.0;
				for (std::size_t i = from; i < from + length; ++i)
				{
					heard.finite &= std::isfinite(out[i]);
					sum += static_cast<double>(out[i]) * out[i];
					heard.most = std::max(heard.most, static_cast<double>(std::abs(out[i])));
				}
				const double level = std::sqrt(sum / static_cast<double>(length));
				if (level < LEAST && heard.emptyAt < 0.0)
					heard.emptyAt = static_cast<double>(from / 2) / s.sampleRate;
				heard.least = std::min(heard.least, level);
			}
			return heard;
		}

		RenderScenario singer(vocal::Style style, int who, double size)
		{
			RenderScenario s;
			s.name = "tract_length";
			s.parameterOverrides = PresetSound::load("Singer with Words");
			for (const auto &[id, value] : {std::pair<const char *, double>{"m1_voice_style", style}, {"m1_voice_singer", who}, {"m1_size", size}})
				s.parameterOverrides.emplace_back(id, static_cast<float>(value));
			return s;
		}

		struct Case { std::string told; std::future<Heard> heard; };

		bool all(std::vector<Case> cases, const char *what)
		{
			bool ok = true;
			for (auto &one : cases)
			{
				const auto heard = one.heard.get();
				ok &= heard.there();
				std::printf("    %-34s weakest %.5f, loudest %.3f%s\n", one.told.c_str(), heard.least, heard.most, heard.there() ? "" : ("  SILENT at " + std::to_string(heard.emptyAt) + " s").c_str());
			}
			std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
			return ok;
		}

		// A note is held, and the knob goes down to one end, up to the other, then home.
		bool underTheHand()
		{
			std::vector<Case> cases;
			for (int style = 0; style < vocal::StyleCount; ++style)
				for (int who = 0; who < (style == vocal::Words ? SINGER_COUNT : 1); ++who)
					cases.push_back({std::string(vocal::STYLES[style]) + ", " + vocal::SINGERS[who], std::async(std::launch::async, [style, who]
					{
						const double home = vocal::TRACT_LENGTHS[who];
						auto s = singer(static_cast<vocal::Style>(style), who, home);
						s.durationSeconds = 4.0;
						s.events.push_back(ScenarioEvent::noteOn(0.0, 55, 0.8f));
						const double stops[] = {home, PARAM_SIZE_MIN, PARAM_SIZE_MAX, home};
						for (int leg = 0; leg < 3; ++leg)
							for (int k = 1; k <= 40; ++k)
								s.events.push_back(ScenarioEvent::parameterChange(0.6 + leg + 0.02 * k, "m1_size", static_cast<float>(stops[leg] * std::pow(stops[leg + 1] / stops[leg], k / 40.0))));
						return listen(s, 4.0);
					})});
			return all(std::move(cases), "a held voice is heard from one end of Tract Length to the other");
		}

		// Struck while the mouth is short already, low and high, with the sound that was reported.
		bool struckShort()
		{
			std::vector<Case> cases;
			for (const double size : {PARAM_SIZE_MIN, static_cast<double>(REPORTED), 0.08})
				for (const int note : {40, 55, 72})
					cases.push_back({"as reported, " + std::to_string(size).substr(0, 4) + " m, note " + std::to_string(note), std::async(std::launch::async, [size, note]
					{
						auto s = singer(vocal::Words, SingerMan, size);
						for (const auto &[id, value] : {std::pair<const char *, float>{"m1_mouth_jaw", 0.32f}, {"m1_mouth_tongue", 0.72f}, {"m1_mouth_height", 0.16f}, {"m1_mouth_lips", 0.54f},
							{"m1_mouth_larynx", 0.18f}, {"m1_mouth_velum", 0.31f}, {"m1_hardness", 0.32f}, {"m1_out_mix", 1.0f}})
							s.parameterOverrides.emplace_back(id, value);
						s.durationSeconds = 1.6;
						s.events.push_back(ScenarioEvent::noteOn(0.0, note, 0.8f));
						return listen(s, 1.6);
					})});
			return all(std::move(cases), "struck in a mouth that is short already, it is heard");
		}

		// Whatever plays in front of that body.
		bool anyoneElse()
		{
			std::vector<Case> cases;
			for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
				for (const double size : {PARAM_SIZE_MIN, PARAM_SIZE_MAX})
					cases.push_back({"exciter " + std::to_string(exciter) + ", " + std::to_string(size).substr(0, 4) + " m", std::async(std::launch::async, [exciter, size]
					{
						RenderScenario s;
						s.name = "tract_exciter";
						s.durationSeconds = 1.2;
						s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_VOCAL_TRACT)}, {"m1_exciter", static_cast<float>(exciter)}, {"m1_size", static_cast<float>(size)}};
						for (double t = 0.0; t < 1.2; t += 0.1)
							s.events.push_back(ScenarioEvent::noteOn(t, 55, 0.8f));
						return listen(s, 1.2);
					})});
			return all(std::move(cases), "so is whatever else excites it, at both ends");
		}
	}

	bool TractLengthTest::run()
	{
		bool ok = underTheHand();
		ok &= struckShort();
		ok &= anyoneElse();
		return ok;
	}
}
