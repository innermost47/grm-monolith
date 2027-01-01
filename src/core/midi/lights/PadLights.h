// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>
#include <optional>
#include <set>
#include <vector>
#include "core/midi/MidiPorts.h"
#include "core/midi/MidiRoutes.h"
#include "models/midi/PadLight.hpp"

namespace instrument
{
	// The pads of the controllers light up with the buttons they press. A pad is told only what has changed, by a thread of its own: a slow
	// controller makes neither the window nor the sound wait. Standalone, interface thread: in a DAW the controllers are the host's.
	class PadLights
	{
	public:
		PadLights(juce::PropertySet &settings, const MidiRoutes &routes, MidiPorts::Open open = {}); // `open`: for a test, which says what is plugged
		~PadLights();

		// At every refresh. `touches`: moves with each stroke of a pad, since many put their own light out as they are let go.
		void advance(const std::vector<PadWish> &wishes, unsigned touches, double milliseconds);
		void scan();
		void update(juce::Array<MidiDevice> outputs);

		const juce::Array<MidiDevice> &outputs() const { return found; }
		bool hasLights(const juce::String &name) const { return outputOf(name) != nullptr; } // it can be told something
		bool isOpen(const juce::String &name) const; // false when another application has it
		PadLamp lampOf(const juce::String &name) const;
		void setLamp(const juce::String &name, const PadLamp &lamp); // its pads show themselves for a moment
		void settle(); // until all that was said is sent

	private:
		struct Pad
		{
			juce::String output; // its identifier
			int link = -1;		 // without its source
			bool operator<(const Pad &o) const { return output != o.output ? output < o.output : link < o.link; }
		};
		struct Told { juce::String name; int value = 0; }; // of a controller; 0 when it is out
		const MidiDevice *outputOf(const juce::String &name) const; // of a controller; none when two have that name
		MidiPorts::Send &portOf(const juce::String &output);
		void tell(const Pad &pad, const juce::String &name, int value);
		void putOut(const juce::String &name);

		juce::PropertySet &prefs;
		const MidiRoutes &routes;
		const MidiPorts::Open openPort;
		juce::Array<MidiDevice> found;
		mutable std::map<juce::String, MidiPorts::Send> ports; // those that were opened; empty for one that refused
		std::map<Pad, Told> told;
		std::map<juce::String, double> shown; // until when, by name
		std::map<juce::String, PadLamp> lamps;
		unsigned seen = 0;
		std::optional<double> again; // when to say everything once more
		juce::ThreadPool sender{1};
		juce::MidiDeviceListConnection plugged;
	};
}
