// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/RoomKeyTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/RoomKeyConstants.hpp"
#include "core/RoomKeyDesign.h"
#include "core/RoomKeyRenderer.h"
#include "support/DryMixRenderer.h"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		bool zones()
		{
			using instrument::RoomKeyDesign;
			for (int n = 0; n <= 127; ++n)
				for (int m = 0; m < instrument::NUM_MODULES; ++m)
					if ((RoomKeyDesign::proximity(m, n) > 0.5) != (n / 32 == m))
						return false;
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
			{
				const double centre = 15.5 + 32 * m;
				const auto curve = [=](double x) { return RoomKeyDesign::proximity(m, centre + x); };
				if (curve(0) != 1.0 || curve(16) != 0.5 || curve(8) < 0.93)
					return false;
				for (int i = 1; i <= 32; ++i)
					if (curve(i) != curve(-i) || curve(i) >= curve(i - 1))
						return false;
			}
			return true;
		}

		bool curves()
		{
			using namespace instrument;
			for (int m = 0; m < NUM_MODULES; ++m)
				for (int n = MIDI_NOTE_MIN; n <= MIDI_NOTE_MAX; ++n)
				{
					const auto near = [&](int curve, double phase = 0.0) { return RoomKeyDesign::proximity(m, n, phase, curve); };
					const double height = static_cast<double>(n) / MIDI_NOTE_MAX;
					if (near(RoomKeyNarrow) > near(RoomKeyZone) || near(RoomKeyWide) < near(RoomKeyZone) || near(RoomKeyAlways) != 1.0 ||
						near(RoomKeyHighNear) != height || std::abs(near(RoomKeyLowNear) + height - 1.0) > 1e-12 ||
						near(RoomKeyLowNear, 90.0) != near(RoomKeyLowNear))
						return false;
				}
			// Each module reads its own shape, its phase added to the room's; the others keep theirs.
			auto settings = ParameterRegistry::defaults();
			settings.values[ROOM_KEY_ID] = 1.0f;
			settings.values[ROOM_KEY_PHASE_ID] = 30.0f;
			settings.values["m2_" + std::string(roomkeys::CURVE_ID)] = RoomKeyAlways;
			settings.values["m3_" + std::string(roomkeys::PHASE_ID)] = -90.0f;
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto &shapes = model->roomKeys.shapes;
			return shapes[0].curve == RoomKeyZone && shapes[0].phaseDegrees == 30.0 && shapes[1].curve == RoomKeyAlways &&
				   shapes[2].curve == RoomKeyZone && shapes[2].phaseDegrees == -60.0;
		}

		bool phaseRotation()
		{
			using instrument::RoomKeyDesign;
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				for (int n = 0; n < 128; ++n)
				{
					const double reference = RoomKeyDesign::proximity(m, n);
					if (RoomKeyDesign::proximity(m, (n + 32) % 128, 90) != reference ||
						RoomKeyDesign::proximity(m, (n + 96) % 128, -90) != reference ||
						RoomKeyDesign::proximity(m, n, -180) != RoomKeyDesign::proximity(m, n, 180))
						return false;
				}
			return RoomKeyDesign::proximity(3, 0, 45) == RoomKeyDesign::proximity(3, 127, 45);
		}

		bool arrivals()
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values[instrument::ROOM_KEY_ID] = 1.0f;
			settings.values[instrument::ROOM_KEY_DEPTH_ID] = 1.0f;
			auto model = std::make_unique<instrument::Model>();
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			instrument::RoomKeyRenderer renderer;
			renderer.prepare(DEFAULT_SAMPLE_RATE);
			renderer.configure(model->roomKeys);
			if (renderer.beginSample() != 1.0)
				return false;
			renderer.emit(0, 0, 15, 1, 1, 0);
			renderer.emit(1, 0, 100, 1, 0, 1);
			renderer.attack(0, 0); // Reusing a voice must leave both sounds in flight.
			double left = 0, right = 0, feed = 0, reflected = 0;
			int firstLeft = -1, firstRight = -1;
			for (int i = 0; i < DEFAULT_SAMPLE_RATE; ++i)
			{
				const auto slot = renderer.take();
				if (slot.directLeft && firstLeft < 0)
					firstLeft = i;
				if (slot.directRight && firstRight < 0)
					firstRight = i;
				left += slot.directLeft;
				right += slot.directRight;
				feed += slot.feed;
				for (double sample : slot.left)
					reflected += std::abs(sample);
			}
			model->roomKeys.enabled = false;
			renderer.configure(model->roomKeys);
			const double mix = renderer.beginSample();
			renderer.emit(0, 0, 15, 1, 1, 0);
			for (int i = 0; i < firstLeft; ++i)
				renderer.take();
			const bool attackDuringFade = renderer.take().directLeft > 0;
			for (int i = 0; i < DEFAULT_SAMPLE_RATE * instrument::ROOM_KEY_FADE_SECONDS; ++i)
				renderer.beginSample();
			return firstLeft > 0 && firstRight > firstLeft && left > right && right > 0 &&
				   std::abs(feed - 2) < 1e-9 && reflected > 0 && mix > 0 && mix < 1 &&
				   attackDuringFade && renderer.beginSample() == 0;
		}

		bool noteMarkers()
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values[instrument::ROOM_KEY_ID] = 1.0f;
			settings.values["m1_geom"] = 1.0f;
			settings.values["m2_geom"] = 1.0f;
			auto model = std::make_unique<instrument::Model>();
			auto engine = std::make_unique<instrument::Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !engine->updateModel(*model))
				return false;
			engine->beginBlock();
			engine->noteOn(0, 0.8f);
			engine->noteOn(127, 0.8f);
			engine->triggerSequencerModule(1, 48, 0.8f);
			engine->endBlock();
			const int track = instrument::VOICE_POOL_SIZE;
			if (engine->roomNote(0, 0) != 0 || engine->roomNote(0, 1) != 127 ||
				engine->roomNote(0, track) != -1 || engine->roomNote(1, track) != 48)
				return false;
			engine->beginBlock();
			engine->noteOff(0);
			engine->releaseSequencerModule(1);
			engine->endBlock();
			return engine->roomNote(0, 0) == -1 && engine->roomNote(0, 1) == 127 && engine->roomNote(1, track) == -1;
		}

		bool unchangedStems()
		{
			const std::vector<int> chord{16, 48, 80, 112};
			const auto manual = DryMixRenderer::render({}, chord, 0.8f, 0.1);
			const auto keyed = DryMixRenderer::render({{instrument::ROOM_KEY_ID, 1.0f}}, chord, 0.8f, 0.1);
			return manual.ok && keyed.ok && !manual.left.empty() && manual.left == keyed.left && manual.right == keyed.right;
		}

		int onset(int note, float depth, bool enabled, float distance, bool sequencer, float phase = 0.0f,
				  int curve = instrument::RoomKeyZone)
		{
			RenderScenario scenario;
			scenario.durationSeconds = 0.08;
			scenario.parameterOverrides = {{"m1_geom", 1.0f}, {"m2_geom", 0.0f}, {"m3_geom", 0.0f}, {"m4_geom", 0.0f},
				{"m1_distance", distance}, {"coup_room", 8.0f}, {instrument::ROOM_KEY_ID, enabled ? 1.0f : 0.0f},
				{instrument::ROOM_KEY_DEPTH_ID, depth}, {instrument::ROOM_KEY_PHASE_ID, phase},
				{"m1_" + std::string(instrument::roomkeys::CURVE_ID), static_cast<float>(curve)}};
			scenario.events.push_back(sequencer ? ScenarioEvent::sequencerTrigger(0, 0, note, 1) : ScenarioEvent::noteOn(0, note, 1));
			const auto audio = OfflineRenderer().render(scenario);
			for (size_t i = 0; i < audio.size(); ++i)
				if (std::abs(audio[i]) > 1e-10f)
					return static_cast<int>(i / 2);
			return -1;
		}
	}

	bool RoomKeyTest::run()
	{
		bool ok = zones() && curves() && phaseRotation() && arrivals() && unchangedStems() && noteMarkers();
		for (bool seq : {false, true})
		{
			const int centre = onset(16, 1, true, 3, seq), farTime = onset(70, 1, true, 3, seq);
			const int flat = onset(70, 0, true, 3, seq), middle = onset(70, 0.5f, true, 3, seq);
			const int manual = onset(70, 0, false, 3, seq);
			const int shifted = onset(112, 1, true, 3, seq, -90);
			ok &= shifted > 0 && shifted < middle && onset(112, 1, true, 3, seq) > middle &&
				  onset(70, 0, false, 3, seq, 90) == manual;
			std::printf("RoomKey %s centre %d, depth 0/50/100 %d/%d/%d, manual %d samples\n",
						seq ? "sequencer" : "keyboard", centre, flat, middle, farTime, manual);
			ok &= onset(70, 1, true, 3, seq, 0, instrument::RoomKeyAlways) == centre &&
				  onset(100, 1, true, 3, seq, 0, instrument::RoomKeyHighNear) < onset(30, 1, true, 3, seq, 0, instrument::RoomKeyHighNear);
			ok &= centre > 0 && centre < middle && flat > 0 && flat < middle && middle < farTime && manual > flat &&
				  farTime == onset(70, 1, true, 1, seq) && manual == onset(70, 1, false, 3, seq);
		}
		return ok;
	}
}
