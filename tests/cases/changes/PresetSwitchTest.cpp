// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/PresetSwitchTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		constexpr double SWITCH = 2.0;
		// The ratios compare the engine with itself on the same machine, never with the clock.
		constexpr double REST_SHARE = 0.35;

		double mean(const std::vector<double> &load, size_t from, size_t to)
		{
			return std::accumulate(load.begin() + static_cast<std::ptrdiff_t>(from), load.begin() + static_cast<std::ptrdiff_t>(to), 0.0) /
				   static_cast<double>(to - from);
		}

		double peak(const std::vector<float> &audio, double from, double to)
		{
			float top = 0.0f;
			for (size_t i = static_cast<size_t>(from * DEFAULT_SAMPLE_RATE) * RENDER_CHANNELS;
				 i < std::min(audio.size(), static_cast<size_t>(to * DEFAULT_SAMPLE_RATE) * RENDER_CHANNELS); ++i)
				top = std::max(top, std::abs(audio[i]));
			return top;
		}

		// The factory presets play in a 50 m bare hall that rings for half a minute: heard here in a furnished room.
		PresetSound::Values inSmallRoom(const char *preset)
		{
			auto values = PresetSound::load(preset);
			for (const auto &[id, value] : {std::pair{"coup_room", 5.0f}, {"coup_walls", 6.0f}, {"coup_floor", 4.0f},
											{"coup_ceiling", 4.0f}, {"coup_furnish", 1.0f}})
				values.emplace_back(id, value);
			return values;
		}

		RenderScenario chord(const char *preset)
		{
			RenderScenario s;
			s.parameterOverrides = inSmallRoom(preset);
			for (int note : {48, 55, 60, 64, 67, 72})
				s.events.push_back(ScenarioEvent::noteOn(0.0, note, 0.8f));
			return s;
		}

		bool switched(const char *from, const char *to, bool held)
		{
			auto s = chord(from);
			s.durationSeconds = 14.0;
			for (int note : {48, 55, 60, 64, 67, 72})
				s.events.push_back(ScenarioEvent::noteOff(held ? 3.0 : 1.5, note));
			s.events.push_back(ScenarioEvent::soundChange(SWITCH, inSmallRoom(to)));
			std::vector<double> load;
			const auto audio = OfflineRenderer().render(s, &load);
			const double before = mean(load, 0, 2), after = mean(load, 10, 14);
			const double left = peak(audio, 12.0, 14.0);
			const bool ok = after < REST_SHARE * before && left < 1e-4 && peak(audio, 0.0, SWITCH) > 0.05;
			std::printf("    [%s] %s to %s, keys %s: load x%.2f and peak %.1e ten seconds later\n", ok ? "ok" : "FAIL",
						from, to, held ? "held" : "released", after / before, left);
			return ok;
		}

		// The new instrument answers at once, as loud as when it is loaded first.
		bool playsAfterwards()
		{
			auto s = chord("Voice Organ");
			s.durationSeconds = 8.0;
			s.events.push_back(ScenarioEvent::soundChange(SWITCH, inSmallRoom("Sitar")));
			s.events.push_back(ScenarioEvent::noteOn(6.0, 60, 0.8f));
			RenderScenario alone;
			alone.durationSeconds = 8.0;
			alone.parameterOverrides = inSmallRoom("Sitar");
			alone.events.push_back(ScenarioEvent::noteOn(6.0, 60, 0.8f));
			const double after = peak(OfflineRenderer().render(s), 6.0, 8.0);
			const double fresh = peak(OfflineRenderer().render(alone), 6.0, 8.0);
			const double db = 20.0 * std::log10(after / fresh);
			std::printf("    [%s] a note after the switch is %.2f dB from the preset loaded alone\n", std::abs(db) < 1.0 ? "ok" : "FAIL", db);
			return std::abs(db) < 1.0;
		}
	}

	bool PresetSwitchTest::run()
	{
		bool ok = true;
		for (bool held : {false, true})
		{
			ok &= switched("Voice Organ", "Sitar", held);
			ok &= switched("Sitar", "Piano", held);
			ok &= switched("Piano", "Voice Organ", held);
			ok &= switched("Didgeridoo", "Sitar", held);
		}
		return playsAfterwards() && ok;
	}
}
