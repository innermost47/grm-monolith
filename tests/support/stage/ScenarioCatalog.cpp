// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/ScenarioCatalog.h"
#include <string>
#include "models/bodies/ExciterType.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/room/SurfaceMaterialId.hpp"
#include "support/reference/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		constexpr int LFO_WAVE_COUNT = 5;

		RenderScenario singleModule(const std::string &name, int geometry)
		{
			RenderScenario s;
			s.name = name;
			s.durationSeconds = 0.8;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(geometry)}, {"m2_geom", 0.0f}, {"m1_out_mix", 0.7f}};
			s.events = {ScenarioEvent::noteOn(0.0, 57, 0.8f), ScenarioEvent::noteOff(0.5, 57)};
			return s;
		}

		RenderScenario fullRack(const std::string &name)
		{
			RenderScenario s;
			s.name = name;
			s.parameterOverrides = {
				{"m1_geom", 1.0f}, {"m2_geom", 2.0f}, {"m3_geom", 4.0f}, {"m4_geom", 3.0f},
				{"m1_out_mix", 0.6f}, {"m2_out_mix", 0.6f}, {"m3_out_mix", 0.5f}, {"m4_out_mix", 0.5f},
				{"coup_1_2", 0.4f}, {"coup_2_3", 0.3f}, {"coup_3_4", 0.2f}, {"coup_1_3", 0.25f}};
			return s;
		}
	}

	std::vector<RenderScenario> ScenarioCatalog::build()
	{
		std::vector<RenderScenario> list;

		{
			RenderScenario s;
			s.name = "default_midi";
			s.durationSeconds = 1.5;
			s.events = {ScenarioEvent::noteOn(0.0, 60, 0.8f), ScenarioEvent::noteOff(0.8, 60)};
			list.push_back(s);
		}

		for (int g = 1; g < instrument::GEOM_COUNT; ++g)
			list.push_back(singleModule("geometry_" + std::to_string(g), g));

		for (int b = 0; b < instrument::MATERIAL_COUNT; ++b)
		{
			auto s = singleModule("material_" + std::to_string(b), instrument::GEOM_BAR);
			s.parameterOverrides.push_back({"m1_material", static_cast<float>(b)});
			list.push_back(s);
		}

		for (int e = 0; e < instrument::EXCITER_TYPE_COUNT; ++e)
		{
			auto s = fullRack("sequencer_exciter_" + std::to_string(e));
			s.durationSeconds = 1.0;
			for (int m = 1; m <= 4; ++m)
			{
				const auto prefix = "m" + std::to_string(m) + "_";
				s.parameterOverrides.push_back({prefix + "exciter", static_cast<float>(e)});
				// This fixture represents a 0.6.0 song. New voices are
				// exercised independently by the vocal source tests.
				if (e == instrument::ExciterVoice)
					s.parameterOverrides.push_back({prefix + instrument::vocal::STYLE_ID, static_cast<float>(instrument::vocal::Legacy)});
			}
			s.events = {
				ScenarioEvent::sequencerTrigger(0.0, e % 4, 60 + e, 0.9f),
				ScenarioEvent::sequencerTrigger(0.25, (e + 1) % 4, 48 + e, 0.6f),
				ScenarioEvent::sequencerRelease(0.5, e % 4),
				ScenarioEvent::sequencerRelease(0.6, (e + 1) % 4)};
			list.push_back(s);
		}

		for (int t = 1; t < instrument::LFO_TARGET_COUNT; ++t)
		{
			auto s = singleModule("lfo_target_" + std::to_string(t), 1);
			s.durationSeconds = 0.6;
			s.parameterOverrides.push_back({"m1_lfo_target", static_cast<float>(t)});
			s.parameterOverrides.push_back({"m1_lfo_wave", static_cast<float>(t % LFO_WAVE_COUNT)});
			s.parameterOverrides.push_back({"m1_lfo_rate", 5.0f});
			s.parameterOverrides.push_back({"m1_lfo_depth", 0.7f});
			list.push_back(s);
		}

		{
			auto s = fullRack("full_rack_polyphony");
			s.durationSeconds = 2.0;
			s.parameterOverrides.push_back({"coup_room", 20.0f});
			// A bare stone hall.
			RoomFinishOverrides::append(s.parameterOverrides, instrument::SURFACE_LIMESTONE, instrument::SURFACE_MARBLE, instrument::SURFACE_HARD_PLASTER, 0.0);
			s.parameterOverrides.push_back({"coup_level", 6.0f});
			const int notes[] = {48, 52, 55, 60, 64, 67, 71, 72, 76, 79};
			double t = 0.0;
			for (int n : notes)
			{
				s.events.push_back(ScenarioEvent::noteOn(t, n, 1.0f));
				t += 0.08;
			}
			for (int n : notes)
			{
				s.events.push_back(ScenarioEvent::noteOff(t, n));
				t += 0.05;
			}
			list.push_back(s);
		}

		{
			auto s = fullRack("live_parameter_change");
			s.durationSeconds = 1.2;
			s.events = {
				ScenarioEvent::noteOn(0.0, 60, 0.9f),
				ScenarioEvent::parameterChange(0.3, "m1_thickness", 0.004f),
				ScenarioEvent::parameterChange(0.4, "m1_pitch", 7.0f),
				ScenarioEvent::parameterChange(0.5, "coup_1_2", 0.9f),
				ScenarioEvent::parameterChange(0.6, "coup_room", 35.0f),
				ScenarioEvent::parameterChange(0.7, "m2_material", 3.0f),
				ScenarioEvent::noteOff(0.9, 60)};
			list.push_back(s);
		}

		{
			RenderScenario s;
			s.name = "pan_and_master";
			s.durationSeconds = 0.8;
			s.parameterOverrides = {{"m1_pan", -1.0f}, {"m2_pan", 1.0f}, {"coup_level", -6.0f}};
			s.events = {ScenarioEvent::noteOn(0.0, 64, 1.0f)};
			list.push_back(s);
		}

		for (double sr : {44100.0, 96000.0})
		{
			RenderScenario s;
			s.name = "sample_rate_" + std::to_string(static_cast<int>(sr));
			s.sampleRate = sr;
			s.durationSeconds = 0.8;
			s.events = {ScenarioEvent::noteOn(0.0, 60, 0.8f), ScenarioEvent::noteOff(0.5, 60)};
			list.push_back(s);
		}

		return list;
	}
}
