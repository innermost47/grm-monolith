// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <map>
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/midi/MidiClock.h"
#include "models/midi/MidiDevice.hpp"

namespace instrument
{
	// Only the standalone owns MIDI outputs. The audio thread queues timestamps, never device calls.
	class MidiSync final : private juce::HighResolutionTimer
	{
	public:
		using Send = std::function<void(const juce::MidiMessage &)>;
		using Open = std::function<Send(const juce::String &)>;
		explicit MidiSync(juce::PropertySet &settings, Open open = {});
		~MidiSync() override;
		void scan();
		void update(juce::Array<MidiDevice> devices);
		void select(const MidiDevice &device);
		void transport(bool enabled);
		bool transport() const { return commands; }
		bool selected(const MidiDevice &device) const { return wanted.contains(device); }
		bool connected(const MidiDevice &device) const { return outputs.count(device.id) != 0; }
		const auto &available() const { return found; }
		const auto &selected() const { return wanted; }
		std::function<void()> changed;

		void render(const TransportState &state, double rate, int start, int end, double time);
		void stop();

	private:
		void hiResTimerCallback() override;
		void push(MidiPulse pulse);
		void close(const juce::String &id);
		juce::PropertySet &prefs;
		Open openPort;
		juce::Array<MidiDevice> found, wanted;
		std::map<juce::String, std::pair<Send, bool>> outputs; // sender and whether the port received Start or Continue
		juce::CriticalSection lock;
		bool commands;
		MidiClock clock;
		std::atomic<bool> enabled{false};
		static constexpr int CAPACITY = 512;
		std::array<MidiPulse, CAPACITY> queue;
		juce::AbstractFifo fifo{CAPACITY};
		juce::MidiDeviceListConnection plugged;
	};
}
