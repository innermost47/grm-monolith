// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/midi/MidiMerge.h"
#include "core/midi/MidiRoutes.h"

namespace instrument
{
	// The controllers plugged into the Standalone, each heard as itself: JUCE's own player mixes them all together.
	class ControllerInputs final : private juce::MidiInputCallback
	{
	public:
		ControllerInputs(juce::AudioDeviceManager &devices, MidiRoutes &routes);
		~ControllerInputs() override;

		static juce::Array<MidiDevice> plugged();
		void update(const juce::Array<MidiDevice> &connected);
		void receive(const juce::String &identifier, const juce::MidiMessage &message);
		void prepare(double sampleRate);
		// Audio thread: what each has sent since the last block.
		void collect(MidiMerge<MidiRoutes::SOURCES> &streams, int numSamples);

	private:
		void handleIncomingMidiMessage(juce::MidiInput *input, const juce::MidiMessage &message) override;
		void look(); // for controllers that were not there

		juce::AudioDeviceManager &devices;
		MidiRoutes &routes;
		std::array<juce::MidiMessageCollector, MidiRoutes::SOURCES> collectors;
		juce::CriticalSection naming;
		std::array<juce::String, midiroute::MOST_DEVICES> ids; // an unplugged source keeps its slot
		juce::MidiDeviceListConnection watching;
	};
}
