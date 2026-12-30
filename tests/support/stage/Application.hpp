// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "PluginProcessor.h"
#include "core/projects/ProjectManager.h"
#include "core/projects/StandaloneSession.h"

namespace grmtest::editor
{
	// The standalone application without its window nor its audio. What it finds from one start to the next is in `settings`, where JUCE
	// keeps its session: another one made with the same settings is the application started again.
	struct Application
	{
		Application(const juce::File &presets, juce::PropertySet &kept, std::unique_ptr<instrument::LinkClock> link = {}) : settings(kept)
		{
			juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
			processor = std::make_unique<GrmMonolithAudioProcessor>(presets);
			juce::MemoryBlock session;
			if (session.fromBase64Encoding(settings.getValue("filterState")) && session.getSize() > 0)
				processor->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
			processor->runAlone(devices, settings, std::move(link));
		}
		instrument::ProjectManager &project() { return processor->standalone()->project; }
		juce::AudioProcessorValueTreeState &state() { return processor->getAPVTS(); }
		float read(const char *id) { return state().getRawParameterValue(id)->load(); }

		juce::PropertySet &settings;
		juce::AudioDeviceManager devices;
		std::unique_ptr<GrmMonolithAudioProcessor> processor;
	};
}
