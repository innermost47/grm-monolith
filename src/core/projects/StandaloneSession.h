// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/midi/ComputerKeys.h"
#include "core/midi/ControllerInputs.h"
#include "core/midi/MidiSync.h"
#include "core/midi/lights/PadLights.h"
#include "core/midi/LinkClock.h"
#include "models/sequencer/SequencerData.h"
#include "core/projects/ProjectManager.h"
#include "core/recording/MasterRecorder.h"
#include "core/recording/TakePlayer.h"
#include "core/recording/TakeSession.h"
#include "core/video/FilmRecorder.h"

namespace instrument
{
	// What only exists without a DAW: the application's own audio and MIDI devices, its settings, its project.
	struct StandaloneSession : private juce::ChangeListener
	{
		StandaloneSession(GrmMonolithAudioProcessor &processor, MidiRoutes &routes, juce::AudioDeviceManager &itsDevices, juce::PropertySet &itsSettings,
						  SequencerData &sequence, std::unique_ptr<LinkClock> clock)
			: devices(itsDevices), settings(itsSettings), controllers(itsDevices, routes),
			  computer(itsSettings, [this](const juce::MidiMessage &message) { controllers.receive(ComputerKeys::device().id, message); }), sync(itsSettings), lights(itsSettings, routes), project(processor, itsSettings),
			  link(std::move(clock)), recorder(itsSettings), film(recorder), exporter(itsSettings), editing(takes, exporter, itsSettings), data(sequence)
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
		ComputerKeys computer;
		MidiSync sync;
		PadLights lights;
		ProjectManager project;
		std::unique_ptr<LinkClock> link;
		MasterRecorder recorder;
		FilmRecorder film;
		TakePlayer takes;
		TakeExporter exporter;
		TakeSession editing; // the take that is open

	private:
		void changeListenerCallback(juce::ChangeBroadcaster *) override; // the delays of the device

		SequencerData &data;
		static constexpr const char *HOME_KEY = "homeAtStart";
	};
}
