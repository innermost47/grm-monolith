// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/OfflineRenderer.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/modules/Settings.hpp"

namespace grmtest
{
	namespace
	{
		void applyModel(instrument::Engine &engine, const instrument::Settings &settings, double sampleRate)
		{
			auto model = std::make_unique<instrument::Model>();
			instrument::NetworkSolver::solve(settings, sampleRate, *model);
			engine.updateModel(*model);
		}

		void applyEvent(instrument::Engine &engine, instrument::Settings &settings, double sampleRate, const ScenarioEvent &event)
		{
			switch (event.type)
			{
			case ScenarioEventType::NoteOn:
				engine.noteOn(event.note, event.velocity);
				break;
			case ScenarioEventType::NoteOff:
				engine.noteOff(event.note);
				break;
			case ScenarioEventType::SequencerTrigger:
				engine.triggerSequencerModule(event.moduleIndex, event.note, event.velocity, event.touch);
				break;
			case ScenarioEventType::SequencerRelease:
				engine.releaseSequencerModule(event.moduleIndex);
				break;
			case ScenarioEventType::ParameterChange:
				settings.values[event.parameterId] = event.parameterValue;
				applyModel(engine, settings, sampleRate);
				break;
			case ScenarioEventType::SoundChange:
				for (const auto &[id, value] : event.sound)
					settings.values[id] = value;
				applyModel(engine, settings, sampleRate);
				break;
			}
		}
	}

	std::vector<float> OfflineRenderer::render(const RenderScenario &scenario, std::vector<double> *load) const
	{
		instrument::Settings settings = instrument::ParameterRegistry::defaults();
		for (const auto &[id, value] : scenario.parameterOverrides)
			settings.values[id] = value;

		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(scenario.sampleRate, RENDER_BLOCK_SIZE);
		applyModel(*engine, settings, scenario.sampleRate);

		auto events = scenario.events;
		std::stable_sort(events.begin(), events.end(), [](const ScenarioEvent &a, const ScenarioEvent &b)
						 { return a.timeSeconds < b.timeSeconds; });

		const int totalBlocks = static_cast<int>(std::ceil(scenario.durationSeconds * scenario.sampleRate / RENDER_BLOCK_SIZE));
		std::vector<float> output;
		output.reserve(static_cast<size_t>(totalBlocks) * RENDER_BLOCK_SIZE * RENDER_CHANNELS);

		juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		size_t nextEvent = 0;
		instrument::TransportState transport;
		transport.playing = scenario.playing;
		std::chrono::duration<double> spent{};
		const int blocksPerSecond = static_cast<int>(scenario.sampleRate / RENDER_BLOCK_SIZE);

		for (int block = 0; block < totalBlocks; ++block)
		{
			while (nextEvent < events.size() &&
				   static_cast<int>(events[nextEvent].timeSeconds * scenario.sampleRate / RENDER_BLOCK_SIZE) <= block)
			{
				applyEvent(*engine, settings, scenario.sampleRate, events[nextEvent]);
				++nextEvent;
			}

			buffer.clear();
			const auto start = std::chrono::steady_clock::now();
			{
				juce::ScopedNoDenormals noDenormals; // like the plugin's audio callback
				if (scenario.playing)
				{
					transport.ppq = block * RENDER_BLOCK_SIZE / scenario.sampleRate * transport.bpm / 60.0;
					engine->beginBlock(transport);
					engine->renderRange(buffer, 0, RENDER_BLOCK_SIZE);
					engine->endBlock();
				}
				else
					engine->render(buffer);
			}
			spent += std::chrono::steady_clock::now() - start;
			if (load != nullptr && (block + 1) % blocksPerSecond == 0)
			{
				load->push_back(spent.count() * scenario.sampleRate / (blocksPerSecond * RENDER_BLOCK_SIZE));
				spent = {};
			}

			const float *left = buffer.getReadPointer(0);
			const float *right = buffer.getReadPointer(1);
			for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
			{
				output.push_back(left[i]);
				output.push_back(right[i]);
			}
		}

		return output;
	}
}
