// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/midi/ControllerInputs.h"
#include "core/midi/MidiSync.h"
#include "core/midi/LinkClock.h"
#include "models/sequencer/SequencerData.h"
#include "core/projects/ProjectManager.h"

namespace instrument
{
	// What only exists without a DAW: the application's own audio and MIDI devices, its settings, its project.
	struct StandaloneSession : private juce::ChangeListener
	{
		StandaloneSession(GrmMonolithAudioProcessor &processor, MidiRoutes &routes, juce::AudioDeviceManager &itsDevices, juce::PropertySet &itsSettings,
						  SequencerData &sequence, std::unique_ptr<LinkClock> clock)
			: devices(itsDevices), settings(itsSettings), controllers(itsDevices, routes), sync(itsSettings), project(processor, itsSettings),
			  link(std::move(clock)), data(sequence)
		{
			if (link)
			{
				devices.addChangeListener(this);
				changeListenerCallback(nullptr);
			}
		}

		~StandaloneSession() override
		{
			if (link)
				devices.removeChangeListener(this);
		}

		void enableLink(bool on)
		{
			link->enable(on, data.timing().tempo, data.isPlaying.load());
			refreshTempo();
		}

		void refreshTempo()
		{
			data.externalTempo.store(link->enabled() ? static_cast<float>(link->tempo()) : 0.f);
		}

		bool showsHome() const { return settings.getBoolValue(HOME_KEY, true); } // when the application starts
		void showHome(bool shown) { settings.setValue(HOME_KEY, shown); }

		juce::AudioDeviceManager &devices;
		juce::PropertySet &settings;
		ControllerInputs controllers;
		MidiSync sync;
		ProjectManager project;
		std::unique_ptr<LinkClock> link;

	private:
		void changeListenerCallback(juce::ChangeBroadcaster *) override
		{
			auto *device = devices.getCurrentAudioDevice();
			const int out = device ? device->getOutputLatencyInSamples() : 0, in = device ? device->getInputLatencyInSamples() : 0;
			link->latencySamples.store(out);
			const double rate = device ? std::max(1.0, device->getCurrentSampleRate()) : 1.0;
			data.feel.delayed(out / rate, (out + in) / rate);
		}

		SequencerData &data;
		static constexpr const char *HOME_KEY = "homeAtStart";
	};
}
