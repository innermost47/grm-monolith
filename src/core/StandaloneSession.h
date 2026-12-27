// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/ControllerInputs.h"
#include "core/MidiSync.h"
#include "core/ProjectManager.h"

namespace instrument
{
	// What only exists without a DAW: the application's own audio and MIDI devices, its settings, its project.
	struct StandaloneSession
	{
		StandaloneSession(GrmMonolithAudioProcessor &processor, MidiRoutes &routes, juce::AudioDeviceManager &itsDevices, juce::PropertySet &itsSettings)
			: devices(itsDevices), settings(itsSettings), controllers(itsDevices, routes), sync(itsSettings), project(processor, itsSettings) {}

		bool showsHome() const { return settings.getBoolValue(HOME_KEY, true); } // when the application starts
		void showHome(bool shown) { settings.setValue(HOME_KEY, shown); }

		juce::AudioDeviceManager &devices;
		juce::PropertySet &settings;
		ControllerInputs controllers;
		MidiSync sync;
		ProjectManager project;

	private:
		static constexpr const char *HOME_KEY = "homeAtStart";
	};
}
