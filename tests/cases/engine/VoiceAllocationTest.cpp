// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/VoiceAllocationTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/reference/RoomFinishOverrides.h"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		using Overrides = std::vector<std::pair<std::string, float>>;

		RenderScenario scenario(double seconds, Overrides overrides, std::vector<ScenarioEvent> events)
		{
			RenderScenario s;
			s.durationSeconds = seconds;
			s.parameterOverrides = std::move(overrides);
			s.events = std::move(events);
			return s;
		}

		// Left channel between two times.
		std::vector<double> window(const std::vector<float> &x, double sampleRate, double from, double to)
		{
			std::vector<double> out;
			for (size_t f = static_cast<size_t>(from * sampleRate); f < static_cast<size_t>(to * sampleRate) && 2 * f < x.size(); ++f)
				out.push_back(x[2 * f]);
			return out;
		}

		double rmsDb(const std::vector<double> &x)
		{
			double e = 0.0;
			for (double v : x)
				e += v * v;
			return 10.0 * std::log10(e / std::max<size_t>(1, x.size()) + 1e-30);
		}

		double maxStep(const std::vector<double> &x)
		{
			double m = 0.0;
			for (size_t i = 1; i < x.size(); ++i)
				m = std::max(m, std::abs(x[i] - x[i - 1]));
			return m;
		}

		const Overrides SOLO_STRING = {{"m1_geom", static_cast<float>(instrument::GEOM_STRING)}, {"m2_geom", 0.0f}, {"m1_out_mix", 0.7f}, {"coup_1_2", 0.0f}};
	}

	bool VoiceAllocationTest::run()
	{
		const double sr = DEFAULT_SAMPLE_RATE;
		OfflineRenderer renderer;
		bool ok = true;

		// Check both independent inputs, including the legacy both-on setting.
		const auto key = ScenarioEvent::noteOn(0, 60, 0.9f);
		const auto step = ScenarioEvent::sequencerTrigger(0, 0, 60, 0.9f);
		for (bool kb : {false, true})
			for (bool sq : {false, true})
			{
				auto route = SOLO_STRING;
				route.emplace_back("m1_keyboard", kb ? 1.0f : 0.0f);
				route.emplace_back("m1_sequencer", sq ? 1.0f : 0.0f);
				const auto audible = [&](ScenarioEvent event)
				{
					const auto audio = renderer.render(scenario(0.2, route, {event}));
					return rmsDb(window(audio, sr, 0, 0.2)) > -150;
				};
				ok &= audible(key) == kb && audible(step) == sq;
			}
		for (bool keyboard : {false, true})
		{
			const auto input = keyboard ? key : step;
			const auto release = keyboard ? ScenarioEvent::noteOff(0.1, 60) : ScenarioEvent::sequencerRelease(0.1, 0);
			const auto off = ScenarioEvent::parameterChange(0.1, keyboard ? "m1_keyboard" : "m1_sequencer", 0);
			const auto stopped = renderer.render(scenario(0.4, SOLO_STRING, {input, off}));
			const auto released = renderer.render(scenario(0.4, SOLO_STRING, {input, release}));
			ok &= stopped == released;
		}
		// A passive second string must ring through the bridge from either source.
		Overrides passive{{"m1_out_mix", 0.0f}, {"m2_out_mix", 1.0f}, {"m2_geom", static_cast<float>(instrument::GEOM_STRING)},
			{"m2_keyboard", 0.0f}, {"m2_sequencer", 0.0f}, {"coup_1_2", 1.0f}};
		for (auto input : {key, step})
			ok &= rmsDb(window(renderer.render(scenario(0.2, passive, {input})), sr, 0, 0.2)) > -150;
		std::printf("[%s] Independent keyboard and sequencer routes, live release and passive coupling\n", ok ? "PASS" : "FAIL");
		{
			// Only module 2 is heard; the sequencer plays module 1: nothing may sound.
			const auto out = renderer.render(scenario(0.5, {{"m1_out_mix", 0.0f}, {"m2_out_mix", 0.7f}, {"coup_1_2", 0.0f}},
													  {ScenarioEvent::sequencerTrigger(0.0, 0, 60, 1.0f)}));
			const double level = rmsDb(window(out, sr, 0.0, 0.5));
			const bool isolated = level < -150.0;
			std::printf("[%s] a sequencer track excites its module only (other module: %.0f dB)\n", isolated ? "PASS" : "FAIL", level);
			ok &= isolated;
		}

		{
			// One key bowed nine times without being lifted: the ninth note takes the place of the first, which must fade, not click.
			Overrides bowed = SOLO_STRING;
			bowed.push_back({"m1_exciter", static_cast<float>(instrument::ExciterBow)});
			std::vector<ScenarioEvent> events;
			for (int n = 0; n <= instrument::MAX_VOICES; ++n)
				events.push_back(ScenarioEvent::noteOn(0.05 * n, 57, 0.8f));
			const auto out = renderer.render(scenario(0.6, bowed, events));
			const double stealTime = 0.05 * instrument::MAX_VOICES;
			const double before = maxStep(window(out, sr, stealTime - 0.04, stealTime - 0.001));
			const double during = maxStep(window(out, sr, stealTime, stealTime + 0.02));
			const bool smooth = during <= 2.0 * before;
			std::printf("[%s] stealing a voice fades it out (largest step %.4f vs %.4f before)\n", smooth ? "PASS" : "FAIL", during, before);
			ok &= smooth;
		}

		{
			auto released = [&](float damper)
			{
				Overrides o = SOLO_STRING;
				o.push_back({"m1_release", damper});
				// The smallest, deadest room: the string's own decay, not the room's tail.
				o.push_back({"coup_room", static_cast<float>(instrument::ROOM_SIZE_MIN)});
				RoomFinishOverrides::appendDeadest(o);
				const auto out = renderer.render(scenario(0.8, o, {ScenarioEvent::noteOn(0.0, 57, 1.0f), ScenarioEvent::noteOff(0.3, 57)}));
				return rmsDb(window(out, sr, 0.5, 0.8));
			};
			const double drop = released(0.0f) - released(1.0f);
			const bool damped = drop >= 20.0;
			std::printf("[%s] the damper shortens a released note (%.1f dB quieter 0.2 s after release)\n", damped ? "PASS" : "FAIL", drop);
			ok &= damped;
		}

		{
			Overrides held = SOLO_STRING;
			held.push_back({"m1_exciter", static_cast<float>(instrument::ExciterBow)});
			const auto out = renderer.render(scenario(32.0, held, {ScenarioEvent::noteOn(0.0, 57, 0.8f)}));
			const double level = rmsDb(window(out, sr, 31.5, 32.0));
			const bool sustained = level > -60.0;
			std::printf("[%s] a held bowed note still sounds after 31.5 s (%.1f dB)\n", sustained ? "PASS" : "FAIL", level);
			ok &= sustained;
		}

		return ok;
	}
}
