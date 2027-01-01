// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <juce_core/juce_core.h>
#include "core/modules/PlaceConstants.hpp"
#include "core/midi/MidiRouteConstants.hpp"
#include "models/midi/MidiDevice.hpp"

namespace instrument
{
	// Who plays what: each place that keys play listens to one MIDI channel or to all, and, in the Standalone, to some controllers or to all. In a
	// DAW the controllers are the host's business, and the channel tells them apart.
	// The interface chooses, the audio thread asks; nothing is locked between them.
	class MidiRoutes
	{
	public:
		// Where a message comes from: the host, the keyboard on the screen (which plays every place), then the controllers.
		enum Source { HOST, WINDOW, FIRST_DEVICE };
		static constexpr int SOURCES = FIRST_DEVICE + midiroute::MOST_DEVICES;
		static constexpr unsigned EVERY_PLACE = (1u << place::PLAYED) - 1u;

		using Channels = std::array<const std::atomic<float> *, place::PLAYED>; // the choice of each place; nullptr for one that has none, and hears them all
		explicit MidiRoutes(const Channels &channels);

		// Audio thread: the places that hear it, one bit each. What a key has played, it also releases, whatever was chosen meanwhile.
		unsigned heard(int source, int channel) const;
		unsigned press(int source, int channel, int note);
		unsigned lift(int source, int channel, int note);
		unsigned changed(); // the places that listen elsewhere since the last call
		void forget();		// every key is up

		// Interface.
		int sourceOf(const MidiDevice &device); // it gets one the first time it is seen; HOST when there are too many
		void connected(const juce::Array<MidiDevice> &devices);
		const juce::Array<MidiDevice> &plugged() const { return present; }
		int liveSource(int saved) const { return live[static_cast<std::size_t>(saved)].load(std::memory_order_relaxed); }
		const juce::Array<MidiDevice> &devicesOf(int module) const { return chosen[static_cast<std::size_t>(module)]; } // none: every one
		void choose(int module, juce::Array<MidiDevice> devices);
		juce::String nameOf(int source) const;
		const MidiDevice *deviceOf(int source) const; // nullptr for the host and for the window
		int version() const { return versions; } // moves with each choice, for whoever shows it
		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement *xml); // nullptr: an older session, where every controller plays every module

		// The last key, for whoever looks for the channel of a pad: source, channel and note, or -1.
		struct Key
		{
			int source = -1, channel = 0, note = 0;
		};
		Key lastKey() const;

	private:
		int channelOf(std::size_t place) const { return channels[place] != nullptr ? juce::roundToInt(channels[place]->load(std::memory_order_relaxed)) : midiroute::EVERY_CHANNEL; }
		void refresh();
		int match(const MidiDevice &device) const;
		static constexpr std::uint32_t EVERY_SOURCE = ~0u;
		static_assert(SOURCES <= 32);
		const Channels channels;
		std::array<std::atomic<std::uint32_t>, place::PLAYED> sources;
		std::array<std::uint32_t, place::PLAYED> knownSources;
		std::array<int, place::PLAYED> knownChannels{};
		std::array<std::array<std::array<std::uint8_t, 128>, midiroute::CHANNELS>, SOURCES> held{};
		std::atomic<int> last{-1};
		std::array<juce::Array<MidiDevice>, place::PLAYED> chosen;
		juce::Array<MidiDevice> known; // in the order of their sources
		juce::Array<MidiDevice> present;
		std::array<std::atomic<int>, SOURCES> live{};
		int versions = 0;
	};
}
